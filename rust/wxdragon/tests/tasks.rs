//! GUI regression for `call_after` and the tasks built on it. Requires a desktop.
use std::cell::{Cell, RefCell};
use std::future::Future;
use std::pin::Pin;
use std::rc::Rc;
use std::sync::{Arc, Mutex};
use std::task::{Context, Poll, Waker};
use std::thread;
use std::time::Duration;
use wxdragon::prelude::*;
use wxdragon::tasks;

/// A value another thread delivers, to await without an async runtime.
struct Delivery<T>(Arc<Mutex<(Option<T>, Option<Waker>)>>);

impl<T> Future for Delivery<T> {
    type Output = T;

    fn poll(self: Pin<&mut Self>, cx: &mut Context<'_>) -> Poll<T> {
        let mut state = self.0.lock().unwrap();
        match state.0.take() {
            Some(value) => Poll::Ready(value),
            None => {
                state.1 = Some(cx.waker().clone());
                Poll::Pending
            }
        }
    }
}

/// Runs `work` on a new thread and delivers its result.
fn on_thread<T: Send + 'static>(work: impl FnOnce() -> T + Send + 'static) -> Delivery<T> {
    let state = Arc::new(Mutex::new((None, None::<Waker>)));
    let delivered = state.clone();
    thread::spawn(move || {
        let value = work();
        let waker = {
            let mut state = delivered.lock().unwrap();
            state.0 = Some(value);
            state.1.take()
        };
        if let Some(waker) = waker {
            waker.wake();
        }
    });
    Delivery(state)
}

fn pause() -> Delivery<()> {
    on_thread(|| thread::sleep(Duration::from_millis(20)))
}

struct SetOnDrop(Rc<Cell<bool>>);

impl Drop for SetOnDrop {
    fn drop(&mut self) {
        self.0.set(true);
    }
}

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    let finished = Rc::new(Cell::new(false));
    let finished_in_loop = finished.clone();
    let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
    let timer_in_loop = timer_store.clone();

    // Queued before the application exists, so it has to wait for the event loop.
    let early = Arc::new(Mutex::new(false));
    let early_ran = early.clone();
    wxdragon::call_after(move || *early_ran.lock().unwrap() = true);

    wxdragon::main(move |app| {
        let frame = Frame::builder().with_title("Tasks").build();

        // Nothing here generates events, so the loop sleeps unless `call_after` wakes it.
        // If it doesn't, this timer ends the test with `finished` unset.
        let timer = Timer::new(&frame);
        let timer_cleanup = timer_in_loop.clone();
        timer.on_tick(move |_| {
            timer_cleanup.borrow_mut().take();
            app.exit_main_loop();
        });
        timer.start(10_000, true);
        timer_in_loop.borrow_mut().replace(timer);

        let polled_inline = Rc::new(Cell::new(false));
        let polled = polled_inline.clone();
        let timer_done = timer_in_loop.clone();
        let finished = finished_in_loop.clone();
        let early = early.clone();
        tasks::spawn_local(async move {
            polled.set(true);
            assert!(is_main_thread());
            assert!(*early.lock().unwrap(), "a callback queued before the app existed did not run");

            // A result from another thread arrives while the loop is asleep.
            assert_eq!(on_thread(|| 6 * 7).await, 42);
            assert!(is_main_thread(), "the task moved off the GUI thread");

            // More callbacks than one drain used to take, queued from another thread.
            let order = Arc::new(Mutex::new(Vec::new()));
            let order_in_thread = order.clone();
            on_thread(move || {
                for n in 0..25 {
                    let order = order_in_thread.clone();
                    wxdragon::call_after(move || order.lock().unwrap().push(n));
                }
            })
            .await;
            pause().await;
            assert_eq!(*order.lock().unwrap(), (0..25).collect::<Vec<_>>());

            // An awaited task hands back its output, and a dropped one is cancelled.
            assert_eq!(
                tasks::spawn_local(async {
                    pause().await;
                    7
                })
                .await,
                7
            );
            let dropped = Rc::new(Cell::new(false));
            let guard = SetOnDrop(dropped.clone());
            drop(tasks::spawn_local(async move {
                let _guard = guard;
                std::future::pending::<()>().await;
            }));
            pause().await;
            assert!(dropped.get(), "dropping a task did not drop its future");

            // A window's tasks stop when it is destroyed.
            let child = Frame::builder().with_title("Owner").build();
            let cancelled = Rc::new(Cell::new(false));
            let completed = Rc::new(Cell::new(false));
            let guard = SetOnDrop(cancelled.clone());
            let completed_in_task = completed.clone();
            tasks::spawn_for(&child, async move {
                let _guard = guard;
                for _ in 0..1_000 {
                    pause().await;
                }
                completed_in_task.set(true);
            });
            pause().await;
            assert!(!cancelled.get(), "the window's task ended before the window did");
            child.destroy();
            for _ in 0..100 {
                if cancelled.get() {
                    break;
                }
                pause().await;
            }
            assert!(cancelled.get(), "destroying the window did not cancel its task");
            assert!(!completed.get());

            finished.set(true);
            timer_done.borrow_mut().take();
            app.exit_main_loop();
        })
        .detach();
        assert!(!polled_inline.get(), "spawn_local polled the future before returning");
    })
    .expect("could not initialize wxWidgets for the tasks regression");
    assert!(finished.get(), "the task did not finish");
}

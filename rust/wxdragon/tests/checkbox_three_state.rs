//! GUI regression for the state of a three-state checkbox. Requires a desktop.
use std::cell::{Cell, RefCell};
use std::rc::Rc;
use wxdragon::prelude::*;

fn verify_states(frame: Frame) {
    let three = CheckBox::builder(&frame)
        .with_label("Three states")
        .with_style(CheckBoxStyle::ThreeState | CheckBoxStyle::AllowUserThirdState)
        .build();
    assert!(three.is_three_state());
    assert!(three.is_third_state_allowed_for_user());
    assert_eq!(three.get_three_state_value(), CheckBoxState::Unchecked);

    three.set_three_state_value(CheckBoxState::Undetermined);
    assert_eq!(three.get_three_state_value(), CheckBoxState::Undetermined);
    assert!(!three.is_checked());

    three.set_three_state_value(CheckBoxState::Checked);
    assert_eq!(three.get_three_state_value(), CheckBoxState::Checked);
    assert!(three.is_checked());

    three.set_value(false);
    assert_eq!(three.get_three_state_value(), CheckBoxState::Unchecked);

    let only_program = CheckBox::builder(&frame).with_style(CheckBoxStyle::ThreeState).build();
    assert!(only_program.is_three_state());
    assert!(!only_program.is_third_state_allowed_for_user());

    let two = CheckBox::builder(&frame).with_value(true).build();
    assert!(!two.is_three_state());
    assert_eq!(two.get_three_state_value(), CheckBoxState::Checked);
    // A two-state checkbox has no third state, so it is unchecked instead.
    two.set_three_state_value(CheckBoxState::Undetermined);
    assert_eq!(two.get_three_state_value(), CheckBoxState::Unchecked);
}

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    let finished = Rc::new(Cell::new(false));
    let finished_in_loop = finished.clone();
    let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
    let timer_in_loop = timer_store.clone();
    wxdragon::main(move |app| {
        let frame = Frame::builder().with_title("Three-state checkbox").build();
        // Install the exit timer first: caught assertion panics must not hang the test.
        let timer = Timer::new(&frame);
        let timer_cleanup = timer_in_loop.clone();
        timer.on_tick(move |_| {
            timer_cleanup.borrow_mut().take();
            app.exit_main_loop();
        });
        timer.start(100, true);
        timer_in_loop.borrow_mut().replace(timer);

        verify_states(frame);
        finished_in_loop.set(true);
    })
    .expect("could not initialize wxWidgets for three-state checkbox regressions");
    assert!(finished.get(), "three-state checkbox assertions did not finish");
}

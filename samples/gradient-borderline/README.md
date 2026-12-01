# Gradient borderline sample

The six cards show every combination of linear, radial, and conic gradients with
`OBJECT_BOUNDING_BOX` and `USER_SPACE` units. Each card initially shows a gradient
borderline over a translucent dark dim. A light and dark checkerboard behind the
cards makes their alpha visible.

The sample calls `Ui::Extension::View::SetBorderlineGradient()` after setting the
card's borderline width, offset, and corner radius. The extension function
updates the View's internal borderline visual.

The visible gradient start offset animates by default. The borderline uses
`Extension::View::BorderlineGradientStartOffset()` to add an entry to a
`ViewAnimationSpec` before applying it to each card.
Click the control below the cards or press Space/P to pause or resume. Press
M to toggle a white color multiplier with 45% alpha. D swaps the gradient
borderline and dim for the same background gradient, then swaps them back. The two
buttons below the animation control provide the same toggles. Press Escape/Back
(EXIT) to quit.

From `dali-ui/samples`, build with the workspace's `build_dali.sh` script. The
sample executable is `gradient-borderline.example`.

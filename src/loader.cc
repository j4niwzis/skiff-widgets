export module skiff.widgets.loader;

import std;
import skia;
import skiff.paint;
import skiff.scene;
import skiff.nodes;
export import skiff.widgets.theme;
export import skiff.widgets.erased;

export namespace skiff::widgets {

// What is loading, as Telegram Desktop's radial loader shows it: a dark disc
// and, spinning in it, a white arc -- as long as the progress, where it is
// known, a short one turning where it is not -- and a cross in the middle to
// stop it. A node of the toolkit's to draw: the program says only how far.
// Pressed, it does `onPress` -- the program stops what is loading, or, where
// it was stopped (an arrow down in the disc then), starts it again.
namespace internal {
template <class OnPress = skiff::scene::NoAction> class RadialLoader : public skiff::scene::Node {
public:
  // Made with nothing only where what it calls is made so: a lambda that
  // captures is not, and its default argument, read as libstdc++ asks
  // whether this is (a tuple of them: a column holding it), was an error
  // there rather than an answer.
  explicit RadialLoader()
    requires(std::default_initializable<OnPress>)
      : RadialLoader(44.0f) {}
  explicit RadialLoader(float size, OnPress onPress = {}) : fOnPress(std::move(onPress)) {
    fState.apply({.width = size, .height = size, .cornerRadius = size * 0.5f,
                  .background = skia::colorSetARGB(0x54, 0, 0, 0)});
  }
  // How far, 0 to 1; none where it is not known.
  void setProgress(std::optional<float> done) {
    fProgress = done;
    this->markDamaged();
  }
  // Stopped: no arc, an arrow down to start it again.
  void setStopped(bool stopped) {
    if (fStopped != stopped) {
      fStopped = stopped;
      this->markDamaged();
    }
  }
  [[nodiscard]] bool acceptsInput() const { return skiff::scene::acts(fOnPress); }
  [[nodiscard]] bool onClick(float, float) {
    if (!skiff::scene::acts(fOnPress)) {
      return false;
    }
    this->act();
    return true;
  }
  // What a press asks for, where its action answers: asked as the press is
  // delivered.
  auto onPress()
    requires skiff::scene::Answering<OnPress>
  {
    return std::invoke(fOnPress);
  }

private:
  void act()
    requires skiff::scene::Answering<OnPress>
  {
    skiff::scene::pressLater(fState);
  }
  void act() { std::invoke(fOnPress); }

public:
  // Turning while it is seen: shown, and drawn at the last frames. One shown
  // but not drawn -- in a list's row a screen below the view, made and laid
  // out with it, its picture never asked for (a picture is wanted as it is
  // drawn) -- turned for good, marked at every frame: the window never idle,
  // a slow board's every frame a tick and a layout for a loader no one saw.
  // Drawn again, it turns again from there (drawSelf marks it).
  [[nodiscard]] bool settling() const { return this->visible() && !fStopped && this->seen(); }
  // Turning while it shows; hidden, not ticked -- nor repainted each frame.
  [[nodiscard]] bool wantsTick() const { return fState.fVisible && fState.fAlpha > 0.001f && this->seen(); }
  void update(double nowMs) {
    fAngle = static_cast<float>(std::fmod(nowMs * 0.36, 360.0));  // a turn a second
    // Repainted only while it shows: a hidden one, gone into by a walk that
    // goes everywhere, was repainted at every frame -- an empty square.
    if (this->wantsTick()) {
      this->markDamaged();
    }
  }
  template <class P> void drawSelf(P &p, float alpha) {
    // Seen now: ticked from the next frame, where it had stopped unseen.
    const std::uint64_t now = skiff::scene::work::frameNumber();
    if (!this->seen())
      skiff::scene::work::mark(fState.fId);
    fDrawnAt = now;
    const skia::SkRect &box = fState.fBounds;
    const float line = std::max(2.0f, box.width() / 22.0f);
    const float inset = box.width() * 0.14f;
    const skiff::scene::Colour white = 0xffffffffu;
    if (fStopped) {
      // An arrow down: tdesktop's download mark.
      const float h = box.height() * 0.22f, w = box.width() * 0.14f;
      p.line(box.centerX(), box.centerY() - h, box.centerX(), box.centerY() + h, line, white, alpha);
      p.line(box.centerX() - w, box.centerY() + h - w, box.centerX(), box.centerY() + h, line, white, alpha);
      p.line(box.centerX() + w, box.centerY() + h - w, box.centerX(), box.centerY() + h, line, white, alpha);
      return;
    }
    const float sweep = fProgress ? std::max(12.0f, 360.0f * std::clamp(*fProgress, 0.0f, 1.0f)) : 90.0f;
    p.arc(box.makeInset(inset, inset), fAngle - 90.0f, sweep, line, white, alpha);
    // The cross.
    const float c = box.width() * 0.13f;
    p.line(box.centerX() - c, box.centerY() - c, box.centerX() + c, box.centerY() + c, line, white, alpha);
    p.line(box.centerX() - c, box.centerY() + c, box.centerX() + c, box.centerY() - c, line, white, alpha);
  }

private:
  // Drawn at the last two frames finished (the frame's draw comes after its
  // end): not drawn since, not seen. Never drawn yet: seen for its first two
  // frames -- turning, frames asked for, so that one in view is drawn there.
  [[nodiscard]] bool seen() const {
    const std::uint64_t now = skiff::scene::work::frameNumber();
    return now <= (fDrawnAt != 0 ? fDrawnAt : fMadeAt) + 2;
  }
  std::uint64_t fMadeAt = skiff::scene::work::frameNumber();
  std::uint64_t fDrawnAt = 0;
  std::optional<float> fProgress;
  float fAngle = 0.0f;
  bool fStopped = false;
  [[no_unique_address]] OnPress fOnPress;

public:

private:
};
} // namespace internal

// The loader over AnyAction, taking the action given and erasing it.
template <class OnPress>
class ErasedRadialLoader : public internal::RadialLoader<AnyActionFor<OnPress>> {
  using Base = internal::RadialLoader<AnyActionFor<OnPress>>;

public:
  // Its own handlers, as the wrapper's own: brought in here, so that they
  // are taken for it. Else Node's defaults -- deducing `this`, an exact
  // match for the wrapper -- beat the widget's own, which reach it through
  // the base, and the widget took no key, text or press.
  using Base::onPointer;
  using Base::onKey;
  using Base::onText;
  using Base::onSemantic;
  // Made with nothing only where what it calls is made so: a lambda that
  // captures is not, and its default argument, read as libstdc++ asks
  // whether this is (a tuple of them: a column holding it), was an error
  // there rather than an answer.
  explicit ErasedRadialLoader()
    requires(std::default_initializable<OnPress>)
      : ErasedRadialLoader(44.0f) {}
  explicit ErasedRadialLoader(float size, OnPress onPress = {})
      : internal::RadialLoader<AnyActionFor<OnPress>>(size, AnyActionFor<OnPress>(std::move(onPress))) {}
};
// The loader: made for its action in a release build, over AnyAction
// otherwise.
template <class OnPress = skiff::scene::NoAction>
using RadialLoader = std::conditional_t<kErasedActions && !AnswersPresses<OnPress>, ErasedRadialLoader<OnPress>, internal::RadialLoader<OnPress>>;


} // namespace skiff::widgets

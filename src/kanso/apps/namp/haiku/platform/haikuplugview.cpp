// BView host for HaikuCairoPlugView. See the header for the paint contract.

#include "platform/haikuplugview.h"

#include "pluginterfaces/base/keycodes.h"

#include <Bitmap.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Window.h>

#include <OS.h>

#include <cstring>

namespace Steinberg
{

const uint32 kTickMessage = 'nmpT';
const bigtime_t kTickInterval = 33000;
const bigtime_t kDoubleClickUs = 400000;
const int kDoubleClickSlop = 4;

class HaikuCanvasView : public BView
{
public:
	HaikuCanvasView(BRect frame, HaikuCairoPlugView* owner)
		:
		BView(frame, "NAMp", B_FOLLOW_NONE, B_WILL_DRAW | B_NAVIGABLE),
		fOwner(owner)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	void Draw(BRect) override
	{
		fOwner->blit();
	}

	void MouseDown(BPoint where) override
	{
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
		int32 buttons = 0;
		if (Window() != nullptr && Window()->CurrentMessage() != nullptr)
			Window()->CurrentMessage()->FindInt32("buttons", &buttons);
		fOwner->pointerDown((int)where.x, (int)where.y, buttons);
	}

	void MouseUp(BPoint where) override
	{
		int32 buttons = 0;
		if (Window() != nullptr && Window()->CurrentMessage() != nullptr)
			Window()->CurrentMessage()->FindInt32("buttons", &buttons);
		fOwner->pointerUp((int)where.x, (int)where.y, buttons);
	}

	void MouseMoved(BPoint where, uint32 transit, const BMessage*) override
	{
		fOwner->pointerMove((int)where.x, (int)where.y, transit);
	}

	void KeyDown(const char* bytes, int32 numBytes) override
	{
		if (!fOwner->keyDown(bytes, numBytes))
			BView::KeyDown(bytes, numBytes);
	}

	void MessageReceived(BMessage* message) override
	{
		if (message->what == kTickMessage) {
			fOwner->onTimer();
			return;
		}
		if (message->what == B_MOUSE_WHEEL_CHANGED) {
			BPoint where = ConvertFromScreen(BPoint(0, 0));
			if (Window() != nullptr && Window()->CurrentMessage() != nullptr) {
				BPoint screen;
				if (Window()->CurrentMessage()->FindPoint("be:view_where", &where) != B_OK
					&& Window()->CurrentMessage()->FindPoint("where", &screen) == B_OK)
					where = ConvertFromScreen(screen);
			}
			float deltaY = 0;
			message->FindFloat("be:wheel_delta_y", &deltaY);
			fOwner->pointerWheel((int)where.x, (int)where.y, deltaY);
			return;
		}
		BView::MessageReceived(message);
	}

private:
	HaikuCairoPlugView* fOwner;
};

HaikuCairoPlugView::HaikuCairoPlugView(Vst::EditController* controller, ViewRect* size)
	:
	Vst::EditorView(controller, size)
{
}

HaikuCairoPlugView::~HaikuCairoPlugView()
{
	closeView();
}

tresult PLUGIN_API
HaikuCairoPlugView::isPlatformTypeSupported(FIDString type)
{
	if (type && std::strcmp(type, kPlatformTypeHaikuBView) == 0)
		return kResultTrue;
	return kResultFalse;
}

tresult PLUGIN_API
HaikuCairoPlugView::attached(void* parent, FIDString type)
{
	const tresult result = CPluginView::attached(parent, type);
	if (result != kResultOk)
		return result;
	return isWindowOpen() ? kResultOk : kResultFalse;
}

void
HaikuCairoPlugView::attachedToParent()
{
	BView* parent = static_cast<BView*>(systemWindow);
	if (parent == nullptr)
		return;

	bool locked = parent->LockLooper();
	const bool opened = openView(parent);
	if (opened) {
		onAttached();
		Vst::EditorView::attachedToParent();
		redraw();
	}
	if (locked)
		parent->UnlockLooper();
}

void
HaikuCairoPlugView::removedFromParent()
{
	Vst::EditorView::removedFromParent();
	onRemoved();
	BLooper* looper = mView ? mView->Looper() : nullptr;
	bool locked = looper ? looper->Lock() : false;
	closeView();
	if (locked)
		looper->Unlock();
}

tresult PLUGIN_API
HaikuCairoPlugView::canResize()
{
	return isResizable() ? kResultTrue : kResultFalse;
}

tresult PLUGIN_API
HaikuCairoPlugView::checkSizeConstraint(ViewRect* proposed)
{
	if (!proposed)
		return kInvalidArgument;
	if (!isResizable())
		return kResultFalse;

	int w = proposed->getWidth();
	int h = proposed->getHeight();
	constrainSize(w, h);
	proposed->right = proposed->left + w;
	proposed->bottom = proposed->top + h;
	return kResultTrue;
}

tresult PLUGIN_API
HaikuCairoPlugView::onSize(ViewRect* newSize)
{
	if (!newSize)
		return kInvalidArgument;

	int w = newSize->getWidth();
	int h = newSize->getHeight();
	if (isResizable())
		constrainSize(w, h);

	const bool changed = (w != rect.getWidth() || h != rect.getHeight());
	rect = *newSize;
	rect.right = rect.left + w;
	rect.bottom = rect.top + h;

	if (changed && isWindowOpen()) {
		BLooper* looper = mView->Looper();
		bool locked = looper ? looper->Lock() : false;
		resizeSurfaces(w, h);
		if (mView != nullptr)
			mView->ResizeTo(w, h);
		onResized(w, h);
		mDirty = true;
		redraw();
		if (locked)
			looper->Unlock();
	}
	return kResultTrue;
}

void
HaikuCairoPlugView::setKeyboardFocus(bool wanted)
{
	if (mView == nullptr)
		return;
	mView->MakeFocus(wanted);
}

bool
HaikuCairoPlugView::openView(BView* parent)
{
	closeView();

	int w = rect.getWidth();
	int h = rect.getHeight();
	if (w < 1)
		w = 1;
	if (h < 1)
		h = 1;

	mView = new HaikuCanvasView(BRect(0, 0, w - 1, h - 1), this);
	parent->AddChild(mView);
	if (!resizeSurfaces(w, h)) {
		closeView();
		return false;
	}

	BMessage tick(kTickMessage);
	mRunner = new BMessageRunner(BMessenger(mView), &tick, kTickInterval);
	return true;
}

void
HaikuCairoPlugView::closeView()
{
	delete mRunner;
	mRunner = nullptr;

	if (mSurface != nullptr) {
		cairo_surface_destroy(mSurface);
		mSurface = nullptr;
	}
	delete mBitmap;
	mBitmap = nullptr;

	if (mView != nullptr) {
		mView->RemoveSelf();
		delete mView;
		mView = nullptr;
	}
	mButtonsDown = 0;
	mHaikuButtons = 0;
}

bool
HaikuCairoPlugView::resizeSurfaces(int w, int h)
{
	if (w < 1)
		w = 1;
	if (h < 1)
		h = 1;

	if (mSurface != nullptr) {
		cairo_surface_destroy(mSurface);
		mSurface = nullptr;
	}
	delete mBitmap;
	mBitmap = nullptr;

	mSurface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
	if (cairo_surface_status(mSurface) != CAIRO_STATUS_SUCCESS)
		return false;

	mBitmap = new BBitmap(BRect(0, 0, w - 1, h - 1), B_RGBA32, false);
	if (mBitmap->InitCheck() != B_OK || mBitmap->Bits() == nullptr)
		return false;
	return true;
}

void
HaikuCairoPlugView::redraw()
{
	if (mSurface == nullptr || mBitmap == nullptr)
		return;

	mDirty = false;
	cairo_t* cr = cairo_create(mSurface);
	if (cairo_status(cr) == CAIRO_STATUS_SUCCESS)
		onDraw(cr);
	cairo_destroy(cr);
	cairo_surface_flush(mSurface);

	const int w = cairo_image_surface_get_width(mSurface);
	const int h = cairo_image_surface_get_height(mSurface);
	const int srcStride = cairo_image_surface_get_stride(mSurface);
	const unsigned char* src = cairo_image_surface_get_data(mSurface);
	unsigned char* dst = static_cast<unsigned char*>(mBitmap->Bits());
	const int dstStride = mBitmap->BytesPerRow();
	const int row = w * 4;
	// Cairo ARGB32 is native-endian B,G,R,A on this machine, which is B_RGBA32.
	if (src != nullptr && dst != nullptr && row > 0 && row <= srcStride && row <= dstStride) {
		for (int y = 0; y < h; ++y)
			memcpy(dst + y * dstStride, src + y * srcStride, (size_t)row);
	}

	if (mView != nullptr)
		mView->Invalidate();
}

void
HaikuCairoPlugView::blit()
{
	if (mView == nullptr || mBitmap == nullptr)
		return;
	mView->SetDrawingMode(B_OP_COPY);
	mView->DrawBitmap(mBitmap, BPoint(0, 0));
}

void
HaikuCairoPlugView::onTimer()
{
	onTick();
	if (mDirty)
		redraw();
}

unsigned
HaikuCairoPlugView::pointerMods()
{
	unsigned mods = 0;
	const uint32 held = modifiers();
	if (held & B_SHIFT_KEY)
		mods |= kPointerShift;
	if (held & B_CONTROL_KEY)
		mods |= kPointerControl;
	return mods;
}

int
HaikuCairoPlugView::buttonNumber(int32 mask)
{
	if (mask & B_PRIMARY_MOUSE_BUTTON)
		return 1;
	if (mask & B_TERTIARY_MOUSE_BUTTON)
		return 2;
	if (mask & B_SECONDARY_MOUSE_BUTTON)
		return 3;
	return 0;
}

void
HaikuCairoPlugView::pointerDown(int x, int y, int32 buttons)
{
	const int32 added = buttons & ~mHaikuButtons;
	mHaikuButtons = buttons;
	const int button = buttonNumber(added != 0 ? added : buttons);
	if (button == 0)
		return;

	const bigtime_t now = system_time();
	const int dx = x - mLastPressX;
	const int dy = y - mLastPressY;
	const bool repeat = button == mLastPressButton
		&& (now - mLastPressTime) <= kDoubleClickUs
		&& dx <= kDoubleClickSlop && dx >= -kDoubleClickSlop
		&& dy <= kDoubleClickSlop && dy >= -kDoubleClickSlop;
	mLastPressButton = button;
	mLastPressTime = now;
	mLastPressX = x;
	mLastPressY = y;
	mButtonsDown |= 1u << button;
	onMouseDown(x, y, button, pointerMods(), repeat);
}

void
HaikuCairoPlugView::pointerUp(int x, int y, int32 buttons)
{
	mHaikuButtons = buttons;
	for (int button = 1; button <= 3; ++button) {
		const int32 mask = button == 1 ? B_PRIMARY_MOUSE_BUTTON
			: button == 2 ? B_TERTIARY_MOUSE_BUTTON
			: B_SECONDARY_MOUSE_BUTTON;
		if ((mButtonsDown & (1u << button)) != 0 && (buttons & mask) == 0) {
			mButtonsDown &= ~(1u << button);
			onMouseUp(x, y, button);
		}
	}
}

void
HaikuCairoPlugView::pointerMove(int x, int y, uint32 transit)
{
	if (transit == B_EXITED_VIEW && mButtonsDown == 0)
		onMouseLeave();
	else
		onMouseMove(x, y, pointerMods());
}

void
HaikuCairoPlugView::pointerWheel(int x, int y, float deltaY)
{
	if (deltaY == 0)
		return;
	onMouseWheel(x, y, deltaY > 0 ? 1 : -1, pointerMods());
}

bool
HaikuCairoPlugView::keyDown(const char* bytes, int32 numBytes)
{
	if (bytes == nullptr || numBytes < 1)
		return false;

	int16 code = 0;
	char16 ch = 0;
	const unsigned char b = (unsigned char)bytes[0];
	if (numBytes == 1) {
		switch (b) {
			case B_BACKSPACE: code = KEY_BACK; break;
			case B_RETURN: code = KEY_RETURN; break;
			case B_TAB: code = KEY_TAB; break;
			case B_ESCAPE: code = KEY_ESCAPE; break;
			case B_DELETE: code = KEY_DELETE; break;
			case B_LEFT_ARROW: code = KEY_LEFT; break;
			case B_RIGHT_ARROW: code = KEY_RIGHT; break;
			case B_UP_ARROW: code = KEY_UP; break;
			case B_DOWN_ARROW: code = KEY_DOWN; break;
			case B_HOME: code = KEY_HOME; break;
			case B_END: code = KEY_END; break;
			default:
				if (b >= 32 && b < 127)
					ch = b;
				break;
		}
	}
	if (code == 0 && ch == 0)
		return false;

	int16 mods = 0;
	const uint32 held = modifiers();
	if (held & B_SHIFT_KEY)
		mods |= kShiftKey;
	if (held & B_COMMAND_KEY)
		mods |= kCommandKey;
	if (held & B_CONTROL_KEY)
		mods |= kControlKey;
	if (held & B_OPTION_KEY)
		mods |= kAlternateKey;
	return onKeyDownNative(ch, code, mods);
}

} // namespace Steinberg

// HaikuCairoPlugView — BView embed for the Rations editor.
//
// Same protected hook set as X11PlugView and Win32PlugView: onDraw paints a
// Cairo image surface, input only marks the surface dirty, and the timer
// tick is what draws. Kasen attaches a BView* for kPlatformTypeHaikuBView.
// This view adds one child and blits the surface into it. There is no
// IRunLoop on this platform; BMessageRunner is the tick.

#pragma once

#include "public.sdk/source/vst/vsteditcontroller.h"
#include "pluginterfaces/gui/iplugview.h"
#include "platform/pointermods.h"

#include <View.h>

#include <cairo/cairo.h>

class BBitmap;
class BMessageRunner;

namespace Steinberg
{

class HaikuCanvasView;

class HaikuCairoPlugView : public Vst::EditorView
{
public:
	HaikuCairoPlugView(Vst::EditController* controller, ViewRect* size = nullptr);
	~HaikuCairoPlugView() override;

	tresult PLUGIN_API isPlatformTypeSupported(FIDString type) SMTG_OVERRIDE;
	tresult PLUGIN_API attached(void* parent, FIDString type) SMTG_OVERRIDE;
	void attachedToParent() SMTG_OVERRIDE;
	void removedFromParent() SMTG_OVERRIDE;

	tresult PLUGIN_API canResize() SMTG_OVERRIDE;
	tresult PLUGIN_API checkSizeConstraint(ViewRect* rect) SMTG_OVERRIDE;
	tresult PLUGIN_API onSize(ViewRect* newSize) SMTG_OVERRIDE;

protected:
	virtual void onAttached() {}
	virtual void onRemoved() {}
	virtual void onDraw(cairo_t* cr) = 0;

	virtual void onMouseDown(int x, int y, int button, unsigned mods, bool doubleClick)
	{
		(void)x;
		(void)y;
		(void)button;
		(void)mods;
		(void)doubleClick;
	}
	virtual void onMouseUp(int x, int y, int button)
	{
		(void)x;
		(void)y;
		(void)button;
	}
	virtual void onMouseMove(int x, int y, unsigned mods)
	{
		(void)x;
		(void)y;
		(void)mods;
	}
	virtual void onMouseLeave() {}
	virtual void onMouseWheel(int x, int y, int delta, unsigned mods)
	{
		(void)x;
		(void)y;
		(void)delta;
		(void)mods;
	}

	virtual bool onKeyDownNative(char16 key, int16 keyCode, int16 modifiers)
	{
		(void)key;
		(void)keyCode;
		(void)modifiers;
		return false;
	}

	virtual void onTick() {}

	virtual bool isResizable() const { return false; }
	virtual void constrainSize(int& w, int& h) const
	{
		(void)w;
		(void)h;
	}
	virtual void onResized(int w, int h)
	{
		(void)w;
		(void)h;
	}

	bool requestResize(int w, int h)
	{
		if (!plugFrame)
			return false;
		ViewRect proposed(rect.left, rect.top, rect.left + w, rect.top + h);
		return plugFrame->resizeView(this, &proposed) == kResultTrue;
	}

	void setKeyboardFocus(bool wanted);
	void invalidate() { mDirty = true; }
	bool isWindowOpen() const { return mView != nullptr; }

private:
	friend class HaikuCanvasView;

	bool openView(BView* parent);
	void closeView();
	bool resizeSurfaces(int w, int h);
	void redraw();
	void blit();
	void onTimer();
	void pointerDown(int x, int y, int32 buttons);
	void pointerUp(int x, int y, int32 buttons);
	void pointerMove(int x, int y, uint32 transit);
	void pointerWheel(int x, int y, float deltaY);
	bool keyDown(const char* bytes, int32 numBytes);

	static unsigned pointerMods();
	static int buttonNumber(int32 mask);

	BView* mView = nullptr;
	::BBitmap* mBitmap = nullptr;
	cairo_surface_t* mSurface = nullptr;
	::BMessageRunner* mRunner = nullptr;

	bool mDirty = true;
	unsigned mButtonsDown = 0;
	int32 mHaikuButtons = 0;
	int mLastPressButton = 0;
	bigtime_t mLastPressTime = 0;
	int mLastPressX = 0;
	int mLastPressY = 0;
};

} // namespace Steinberg

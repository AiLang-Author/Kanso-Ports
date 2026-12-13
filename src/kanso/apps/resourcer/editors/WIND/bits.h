// extracts a BBitmap from a Resource

//IMPORTANT!
//Requires libtranslation.so

#include <TranslationUtils.h>
#include <TranslatorFormats.h>
#include <Screen.h>
#include <ColorControl.h>
#include <Bitmap.h>
#include <View.h>
#include "ResourceIO.h"

BBitmap *get_bitmap(long id);
BBitmap *get_bitmap(const char *name);

BBitmap *get_bitmap(long id) {
	return BTranslationUtils::GetBitmap(B_TRANSLATOR_BITMAP,id);
}

BBitmap *get_bitmap(const char *name) {
	return BTranslationUtils::GetBitmap(B_TRANSLATOR_BITMAP,name);
}

#ifndef Render_h
#define Render_h
#include "Type.h"
#include <TFT_eSPI.h>

class RenderClass {
  private:
    RenderClass() = default;

  public:
    RenderClass(const RenderClass&) = delete;
    RenderClass& operator=(const RenderClass&) = delete;

    static    RenderClass& getInstance();
    void      time(TFT_eSPI &tft, Theme &theme);
    void      tick(TFT_eSPI &tft, Theme &theme);
    void      list(TFT_eSPI &tft, Theme &theme, String list[5], int selectedInd, int startInd = 0, bool hideNPP = false, int topOffset = 0);
    void      listNextItem(TFT_eSPI &tft, Theme &theme);
    void      empty(TFT_eSPI &tft, Theme &theme);
    String    getCurrentItem();
    void      pwd(TFT_eSPI &tft, Theme &theme, PwdFile &fileData);
    void      card(TFT_eSPI &tft, Theme &theme, CardFile &fileData);
    void      note(TFT_eSPI &tft, Theme &theme, NoteFile &fileData);
    void      confirmation(TFT_eSPI &tft, Theme &theme,String text, String type = "");
    void      totp(TFT_eSPI &tft, Theme &theme) ;
    void      reset();
};

// Expose a clean global alias
extern RenderClass& Render;
#endif

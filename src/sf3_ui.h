// sf3 - the look of the launcher and the in-game menu: a night-blue panel framed in gold, titles
// in spaced capitals, crimson for what is chosen, slide toggles, and the controller's buttons drawn
// as glyphs. Everything is drawn with ImGui's primitives; the fonts are Noto (third_party/fonts,
// SIL Open Font License 1.1), compiled in by cmake/sf3_fonts.cmake.
#pragma once

#include "sf3_pad.h"

#include <imgui.h>

#include <initializer_list>
#include <string>

namespace rex::ui {
class IUISystem;
}

namespace sf3::ui {

// Palette.
inline constexpr ImVec4 kInk{0.040f, 0.047f, 0.082f, 1.0f};       // behind everything
inline constexpr ImVec4 kNight{0.071f, 0.082f, 0.137f, 1.0f};     // the panel
inline constexpr ImVec4 kNightHi{0.122f, 0.137f, 0.216f, 1.0f};   // a row or field
inline constexpr ImVec4 kNightTop{0.165f, 0.180f, 0.275f, 1.0f};  // hovered
inline constexpr ImVec4 kGold{0.851f, 0.698f, 0.420f, 1.0f};
inline constexpr ImVec4 kGoldBright{0.988f, 0.867f, 0.596f, 1.0f};
inline constexpr ImVec4 kGoldDim{0.522f, 0.416f, 0.235f, 1.0f};
inline constexpr ImVec4 kCrimson{0.733f, 0.188f, 0.204f, 1.0f};
inline constexpr ImVec4 kIvory{0.929f, 0.902f, 0.835f, 1.0f};
inline constexpr ImVec4 kMuted{0.627f, 0.608f, 0.561f, 1.0f};
inline constexpr ImVec4 kGood{0.506f, 0.788f, 0.486f, 1.0f};
inline constexpr ImVec4 kBad{0.937f, 0.459f, 0.400f, 1.0f};

/** Adds the fonts to ReXGlue's ImGui atlas, once. UI thread, outside a frame. */
void LoadFonts(rex::ui::IUISystem& ui);

enum class Font { kTitle, kText, kBold };
ImFont* GetFont(Font font);  // the default font when LoadFonts did not run

/** The size of the panel's units: 1 at 1280x800, larger on a larger window. */
float Scale();
inline float Px(float v) { return v * Scale(); }
/** The body text size in pixels. */
float TextSize();

/** Pushes a font at a size relative to the text size (1 = body text). */
void PushFont(Font font, float relative = 1.0f);
void PopFont();

struct PanelConfig {
  const char* id;        // the ImGui window's name
  const char* title;     // "SPECTRAL FORCE 3"
  const char* subtitle;  // "INNOCENT RAGE"
  const char* tag;       // "LAUNCHER" in the top right corner
  const char* const* tabs;
  int tab_count;
  bool backdrop;         // draw the night sky behind the panel (launcher); else dim the game
};

/**
 * Starts the themed screen: backdrop, frame, title, the tab row (click, LB / RB, Q / E or
 * Page Up / Page Down switch tabs while tab_keys is true) and the scrolling body.
 * Always call EndPanel.
 */
void BeginPanel(const PanelConfig& config, ImGuiIO& io, int* tab, bool tab_keys);

struct Hint {
  // A controller button (Input) or a key's name; keys draw as a key cap.
  int input = -1;
  const char* key = nullptr;
  const char* text = nullptr;
};
/** Ends the body and draws the footer: the hints, and on the right a status line. */
void EndPanel(std::initializer_list<Hint> hints, const std::string& status = {},
              const ImVec4& status_color = kMuted);

/** "SECTION ————" in spaced capitals across the body. */
void Section(const char* text);

/** A slide switch. Returns true when it was clicked or chosen (and flips *value). */
bool Toggle(const char* id, bool* value);

enum class ButtonKind { kNormal, kPrimary, kDanger };
/** A framed button; width or height 0 takes the text's size. */
bool Button(const char* label, ImVec2 size = {0, 0}, ButtonKind kind = ButtonKind::kNormal,
            bool selected = false);

/** One of two choices side by side, like Controller / Keyboard. */
bool Segmented(const char* id, const char* left, const char* right, int* value, float width);

/** A controller button drawn as the console shows it: coloured letters, LB as a tab, etc. */
void DrawGlyph(ImDrawList* list, ImVec2 center, float radius, sf3::pad::Input input,
               bool dim = false);
/** A glyph in the text flow, the size of a line. */
void Glyph(sf3::pad::Input input, bool dim = false);
/** A key cap ("Space", "Shift+W") in the text flow. */
void KeyCap(const char* text, bool dim = false);

/** Muted wrapped text under a setting. */
void Explain(const char* text);

/** Draws text in spaced capitals; returns its width. With list null, only measures. */
float SpacedText(ImDrawList* list, ImFont* font, float size, ImVec2 pos, ImU32 color,
                 const char* text, float spacing);

/** True while the nav cursor is shown on the last item (keyboard or controller focus). */
bool NavFocused();

}  // namespace sf3::ui

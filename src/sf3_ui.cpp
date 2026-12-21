// sf3 - the look of the launcher and the in-game menu. See sf3_ui.h.

#include "sf3_ui.h"

#include <rex/ui/ui_system.h>

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace sf3::ui {
namespace {

#include "sf3_fonts.inc"

ImFont* g_fonts[3] = {};
float g_scale = 1.0f;

ImU32 Col(const ImVec4& c, float alpha = 1.0f) {
  return ImGui::ColorConvertFloat4ToU32({c.x, c.y, c.z, c.w * alpha});
}
ImVec4 Lerp(const ImVec4& a, const ImVec4& b, float t) {
  return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t,
          a.w + (b.w - a.w) * t};
}

// The pushes of BeginPanel, popped by EndPanel.
int g_pushed_colors = 0;
int g_pushed_vars = 0;
void PushColor(ImGuiCol idx, const ImVec4& c) {
  ImGui::PushStyleColor(idx, c);
  ++g_pushed_colors;
}
template <typename T>
void PushVar(ImGuiStyleVar idx, T v) {
  ImGui::PushStyleVar(idx, v);
  ++g_pushed_vars;
}

void Diamond(ImDrawList* list, ImVec2 c, float r, ImU32 color) {
  list->AddQuadFilled({c.x, c.y - r}, {c.x + r, c.y}, {c.x, c.y + r}, {c.x - r, c.y}, color);
}

// The night sky behind the launcher: a dark gradient, a faint compass star like a war map's, and a
// crimson glow along the bottom.
void Backdrop(ImDrawList* list, ImVec2 size) {
  list->AddRectFilledMultiColor({0, 0}, size, Col({0.075f, 0.086f, 0.161f, 1}),
                                Col({0.075f, 0.086f, 0.161f, 1}), Col({0.020f, 0.020f, 0.039f, 1}),
                                Col({0.020f, 0.020f, 0.039f, 1}));
  list->AddRectFilledMultiColor({0, size.y * 0.72f}, size, Col(kCrimson, 0.0f), Col(kCrimson, 0.0f),
                                Col(kCrimson, 0.16f), Col(kCrimson, 0.16f));
  const ImVec2 c{size.x * 0.5f, size.y * 0.5f};
  const float r = std::max(size.x, size.y) * 0.42f;
  const ImU32 line = Col(kGold, 0.05f);
  list->AddCircle(c, r, line, 128, Px(1.5f));
  list->AddCircle(c, r * 0.93f, line, 128, Px(1.0f));
  list->AddCircle(c, r * 0.55f, line, 96, Px(1.0f));
  for (int i = 0; i < 16; ++i) {  // the star: long points on the compass, short ones between
    const float a = i * IM_PI / 8.0f;
    const float len = (i % 2 == 0) ? r * 0.93f : r * 0.55f;
    const float side = r * 0.07f;
    const ImVec2 tip{c.x + std::cos(a) * len, c.y + std::sin(a) * len};
    const ImVec2 l{c.x + std::cos(a - IM_PI / 2) * side, c.y + std::sin(a - IM_PI / 2) * side};
    const ImVec2 rr{c.x + std::cos(a + IM_PI / 2) * side, c.y + std::sin(a + IM_PI / 2) * side};
    list->AddLine(l, tip, line, Px(1.0f));
    list->AddLine(rr, tip, line, Px(1.0f));
  }
}

// The panel's frame: a gold rule, a fine inner rule, and diamonds with short rules at the corners.
void Frame(ImDrawList* list, ImVec2 min, ImVec2 max) {
  list->AddRectFilled({min.x + Px(4), min.y + Px(6)}, {max.x + Px(4), max.y + Px(8)},
                      IM_COL32(0, 0, 0, 90), Px(6));  // shadow
  list->AddRectFilledMultiColor(min, max, Col(kNight, 0.97f), Col(kNight, 0.97f),
                                Col({0.051f, 0.059f, 0.102f, 1}, 0.97f),
                                Col({0.051f, 0.059f, 0.102f, 1}, 0.97f));
  list->AddRect(min, max, Col(kGold, 0.9f), 0, 0, Px(1.6f));
  const float in = Px(6);
  list->AddRect({min.x + in, min.y + in}, {max.x - in, max.y - in}, Col(kGoldDim, 0.65f), 0, 0,
                Px(1.0f));
  const ImVec2 corners[4] = {{min.x, min.y}, {max.x, min.y}, {min.x, max.y}, {max.x, max.y}};
  for (int i = 0; i < 4; ++i) {
    const float sx = (i % 2 == 0) ? 1.0f : -1.0f;
    const float sy = (i < 2) ? 1.0f : -1.0f;
    const ImVec2 c{corners[i].x + sx * in, corners[i].y + sy * in};
    Diamond(list, c, Px(6), Col(kGold));
    Diamond(list, c, Px(2.5f), Col(kNight));
    list->AddLine({c.x + sx * Px(9), c.y + sy * Px(3)}, {c.x + sx * Px(46), c.y + sy * Px(3)},
                  Col(kGold, 0.8f), Px(1.2f));
    list->AddLine({c.x + sx * Px(3), c.y + sy * Px(9)}, {c.x + sx * Px(3), c.y + sy * Px(46)},
                  Col(kGold, 0.8f), Px(1.2f));
  }
  // A diamond in the middle of the top and bottom rules.
  Diamond(list, {(min.x + max.x) * 0.5f, min.y}, Px(5), Col(kGold));
  Diamond(list, {(min.x + max.x) * 0.5f, max.y}, Px(5), Col(kGold));
}

// A rule with a diamond at its middle, under the tabs and over the footer.
void Rule(ImDrawList* list, float x0, float x1, float y) {
  list->AddLine({x0, y}, {x1, y}, Col(kGoldDim, 0.8f), Px(1.0f));
}

}  // namespace

void LoadFonts(rex::ui::IUISystem& ui) {
  if (g_fonts[0]) return;
  ImFontAtlas& atlas = ui.GetFonts();
  auto add = [&](const unsigned char* data, size_t size, const char* name) {
    ImFontConfig config;
    config.FontDataOwnedByAtlas = false;
    std::snprintf(config.Name, sizeof(config.Name), "%s", name);
    return atlas.AddFontFromMemoryTTF(const_cast<unsigned char*>(data), static_cast<int>(size),
                                      18.0f, &config);
  };
  g_fonts[0] = add(k_NotoSerifDisplay_Bold, sizeof(k_NotoSerifDisplay_Bold), "Noto Serif Display Bold");
  g_fonts[1] = add(k_NotoSans_Regular, sizeof(k_NotoSans_Regular), "Noto Sans");
  g_fonts[2] = add(k_NotoSans_Bold, sizeof(k_NotoSans_Bold), "Noto Sans Bold");
}

ImFont* GetFont(Font font) {
  ImFont* f = g_fonts[static_cast<int>(font)];
  return f ? f : ImGui::GetFont();
}

float Scale() { return g_scale; }
float TextSize() { return Px(18.0f); }

void PushFont(Font font, float relative) {
  ImGui::PushFont(GetFont(font), TextSize() * relative);
}
void PopFont() { ImGui::PopFont(); }

float SpacedText(ImDrawList* list, ImFont* font, float size, ImVec2 pos, ImU32 color,
                 const char* text, float spacing) {
  float x = pos.x;
  for (const char* p = text; *p; ++p) {
    const char s[2] = {*p, 0};
    const float w = font->CalcTextSizeA(size, FLT_MAX, 0, s).x;
    if (list) list->AddText(font, size, {x, pos.y}, color, s);
    x += w + spacing;
  }
  return *text ? x - pos.x - spacing : 0.0f;
}

bool NavFocused() {
  return ImGui::IsItemFocused() && GImGui->NavCursorVisible;
}

void BeginPanel(const PanelConfig& config, ImGuiIO& io, int* tab, bool tab_keys) {
  // A tab switched with LB / RB or a key puts the focus on its first item, so that the d-pad goes
  // on from there. The tabs themselves are not in the d-pad's way: LB / RB switch them.
  bool focus_body = false;
  const ImVec2 display = io.DisplaySize;
  g_scale = std::clamp(std::min(display.x / 1280.0f, display.y / 800.0f), 0.7f, 3.0f);

  ImDrawList* back = ImGui::GetBackgroundDrawList();
  if (config.backdrop) {
    Backdrop(back, display);
  } else {
    back->AddRectFilled({0, 0}, display, IM_COL32(4, 5, 10, 170));
  }

  const float margin = config.backdrop ? Px(28) : Px(36);
  const ImVec2 size{std::min(Px(1080), display.x - 2 * margin),
                    config.backdrop ? display.y - 2 * margin : std::min(Px(780), display.y - 2 * margin)};
  const ImVec2 pos{(display.x - size.x) * 0.5f, (display.y - size.y) * 0.5f};

  PushColor(ImGuiCol_WindowBg, {0, 0, 0, 0});
  PushColor(ImGuiCol_ChildBg, {0, 0, 0, 0});
  PushColor(ImGuiCol_Border, {0, 0, 0, 0});
  PushColor(ImGuiCol_Text, kIvory);
  PushColor(ImGuiCol_TextDisabled, kMuted);
  PushColor(ImGuiCol_FrameBg, kNightHi);
  PushColor(ImGuiCol_FrameBgHovered, kNightTop);
  PushColor(ImGuiCol_FrameBgActive, kNightTop);
  PushColor(ImGuiCol_SliderGrab, kGold);
  PushColor(ImGuiCol_SliderGrabActive, kGoldBright);
  PushColor(ImGuiCol_CheckMark, kGold);
  PushColor(ImGuiCol_Button, kNightHi);
  PushColor(ImGuiCol_ButtonHovered, kNightTop);
  PushColor(ImGuiCol_ButtonActive, kGoldDim);
  PushColor(ImGuiCol_Header, kNightTop);
  PushColor(ImGuiCol_HeaderHovered, kNightTop);
  PushColor(ImGuiCol_HeaderActive, kGoldDim);
  PushColor(ImGuiCol_PopupBg, {0.059f, 0.067f, 0.114f, 0.99f});
  PushColor(ImGuiCol_ScrollbarBg, {0, 0, 0, 0});
  PushColor(ImGuiCol_ScrollbarGrab, kGoldDim);
  PushColor(ImGuiCol_ScrollbarGrabHovered, kGold);
  PushColor(ImGuiCol_ScrollbarGrabActive, kGoldBright);
  PushColor(ImGuiCol_NavCursor, kGoldBright);
  PushColor(ImGuiCol_TableRowBg, {0, 0, 0, 0});
  PushColor(ImGuiCol_TableRowBgAlt, {1, 1, 1, 0.025f});
  PushColor(ImGuiCol_TableBorderLight, {kGoldDim.x, kGoldDim.y, kGoldDim.z, 0.35f});
  PushColor(ImGuiCol_TableHeaderBg, {0, 0, 0, 0});
  PushColor(ImGuiCol_ModalWindowDimBg, {0, 0, 0, 0.55f});
  PushColor(ImGuiCol_Separator, kGoldDim);
  PushColor(ImGuiCol_TextSelectedBg, {kGold.x, kGold.y, kGold.z, 0.35f});
  PushVar(ImGuiStyleVar_WindowRounding, 0.0f);
  PushVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  PushVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
  PushVar(ImGuiStyleVar_PopupBorderSize, Px(1.0f));
  PushVar(ImGuiStyleVar_PopupRounding, Px(3.0f));
  PushVar(ImGuiStyleVar_FrameRounding, Px(3.0f));
  PushVar(ImGuiStyleVar_FramePadding, ImVec2{Px(10), Px(6)});
  PushVar(ImGuiStyleVar_ItemSpacing, ImVec2{Px(10), Px(8)});
  PushVar(ImGuiStyleVar_WindowPadding, ImVec2{Px(34), Px(24)});
  PushVar(ImGuiStyleVar_ScrollbarSize, Px(10));
  PushVar(ImGuiStyleVar_ScrollbarRounding, Px(5));
  PushVar(ImGuiStyleVar_GrabMinSize, Px(14));
  PushVar(ImGuiStyleVar_GrabRounding, Px(7));
  PushFont(Font::kText);

  ImGui::SetNextWindowPos(pos);
  ImGui::SetNextWindowSize(size);
  ImGui::Begin(config.id, nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollWithMouse);
  ImDrawList* list = ImGui::GetWindowDrawList();
  const ImVec2 min = pos, max{pos.x + size.x, pos.y + size.y};
  Frame(list, min, max);

  // Title, subtitle and tag.
  const float pad_x = Px(34);
  const float title_size = Px(34);
  const float title_y = min.y + Px(20);
  ImFont* title_font = GetFont(Font::kTitle);
  const float title_w = SpacedText(list, title_font, title_size, {min.x + pad_x, title_y},
                                   Col(kGold), config.title, Px(4.0f));
  ImFont* bold = GetFont(Font::kBold);
  if (config.subtitle) {
    const float sub_size = Px(15);
    SpacedText(list, title_font, sub_size,
               {min.x + pad_x + title_w + Px(18), title_y + title_size - sub_size * 1.45f},
               Col(kIvory, 0.8f), config.subtitle, Px(3.0f));
  }
  if (config.tag) {
    const float tag_size = Px(13);
    const float w = SpacedText(nullptr, bold, tag_size, {}, 0, config.tag, Px(3.0f));
    SpacedText(list, bold, tag_size, {max.x - pad_x - w, title_y + title_size - tag_size * 1.6f},
               Col(kCrimson), config.tag, Px(3.0f));
  }

  // Tabs.
  const float tabs_y = title_y + title_size + Px(22);
  const float tab_size = Px(15);
  const float tab_spacing = Px(2.6f);
  const float tab_h = Px(36);
  if (tab_keys && !io.WantTextInput) {
    int step = 0;
    if (ImGui::IsKeyPressed(ImGuiKey_GamepadL1, false) || ImGui::IsKeyPressed(ImGuiKey_Q, false) ||
        ImGui::IsKeyPressed(ImGuiKey_PageUp, false))
      step = -1;
    if (ImGui::IsKeyPressed(ImGuiKey_GamepadR1, false) || ImGui::IsKeyPressed(ImGuiKey_E, false) ||
        ImGui::IsKeyPressed(ImGuiKey_PageDown, false))
      step = 1;
    if (step) {
      *tab = (*tab + step + config.tab_count) % config.tab_count;
      focus_body = true;
    }
  }
  float x = min.x + pad_x;
  ImGui::PushID("tabs");
  for (int i = 0; i < config.tab_count; ++i) {
    const float w = SpacedText(nullptr, bold, tab_size, {}, 0, config.tabs[i], tab_spacing);
    const float item_w = w + Px(26);
    ImGui::SetCursorScreenPos({x, tabs_y});
    ImGui::PushID(i);
    if (ImGui::InvisibleButton("##tab", {item_w, tab_h})) *tab = i;
    const bool hovered = ImGui::IsItemHovered() || NavFocused();
    ImGui::PopID();
    const bool active = *tab == i;
    if (hovered && !active)
      list->AddRectFilled({x, tabs_y}, {x + item_w, tabs_y + tab_h}, Col(kNightHi, 0.8f), Px(2));
    if (active) {
      list->AddRectFilledMultiColor({x, tabs_y}, {x + item_w, tabs_y + tab_h}, Col(kCrimson, 0.0f),
                                    Col(kCrimson, 0.0f), Col(kCrimson, 0.22f), Col(kCrimson, 0.22f));
      list->AddRectFilled({x + Px(8), tabs_y + tab_h - Px(3)}, {x + item_w - Px(8), tabs_y + tab_h},
                          Col(kCrimson));
    }
    SpacedText(list, bold, tab_size, {x + Px(13), tabs_y + (tab_h - tab_size * 1.3f) * 0.5f},
               Col(active ? kGoldBright : (hovered ? kIvory : kMuted)), config.tabs[i],
               tab_spacing);
    x += item_w + Px(4);
  }
  ImGui::PopID();
  Rule(list, min.x + pad_x * 0.6f, max.x - pad_x * 0.6f, tabs_y + tab_h + Px(1));

  // Body.
  const float footer_h = Px(52);
  ImGui::SetCursorScreenPos({min.x + Px(10), tabs_y + tab_h + Px(6)});
  // One body per tab, so that each tab keeps its own scroll and opens at its own top.
  char body_id[24];
  std::snprintf(body_id, sizeof(body_id), "##body%d", tab ? *tab : 0);
  ImGui::BeginChild(body_id, {size.x - Px(20), max.y - footer_h - (tabs_y + tab_h + Px(6))},
                    ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_NavFlattened);
  if (focus_body) {
    ImGui::SetKeyboardFocusHere();
    ImGui::SetNavCursorVisible(true);
  }
}

void EndPanel(std::initializer_list<Hint> hints, const std::string& status,
              const ImVec4& status_color) {
  ImGui::EndChild();
  ImDrawList* list = ImGui::GetWindowDrawList();
  const ImVec2 wpos = ImGui::GetWindowPos();
  const ImVec2 wsize = ImGui::GetWindowSize();
  const float footer_h = Px(52);
  const float y0 = wpos.y + wsize.y - footer_h;
  const float pad_x = Px(34);
  Rule(list, wpos.x + pad_x * 0.6f, wpos.x + wsize.x - pad_x * 0.6f, y0);

  // Hints: a glyph or key cap, then what it does.
  const float line = TextSize();
  const float cy = y0 + footer_h * 0.5f;
  float x = wpos.x + pad_x;
  ImFont* text_font = GetFont(Font::kText);
  for (const Hint& h : hints) {
    if (h.input >= 0) {
      const float r = line * 0.62f;
      const auto input = static_cast<sf3::pad::Input>(h.input);
      const bool wide = input == sf3::pad::kLB || input == sf3::pad::kRB ||
                        input == sf3::pad::kLT || input == sf3::pad::kRT ||
                        input == sf3::pad::kStart || input == sf3::pad::kBack;
      const float w = wide ? r * 3.0f : r * 2.0f;
      DrawGlyph(list, {x + w * 0.5f, cy}, r, input);
      x += w + Px(6);
    } else if (h.key) {
      const float ks = line * 0.78f;
      const float tw = text_font->CalcTextSizeA(ks, FLT_MAX, 0, h.key).x;
      const float w = tw + Px(14);
      list->AddRectFilled({x, cy - line * 0.62f}, {x + w, cy + line * 0.62f}, Col(kNightHi), Px(3));
      list->AddRect({x, cy - line * 0.62f}, {x + w, cy + line * 0.62f}, Col(kGoldDim), Px(3), 0,
                    Px(1));
      list->AddText(text_font, ks, {x + Px(7), cy - ks * 0.62f}, Col(kIvory), h.key);
      x += w + Px(6);
    }
    if (h.text) {
      list->AddText(text_font, line * 0.9f, {x, cy - line * 0.65f}, Col(kIvory, 0.9f), h.text);
      x += text_font->CalcTextSizeA(line * 0.9f, FLT_MAX, 0, h.text).x + Px(22);
    }
  }
  if (!status.empty()) {
    const float w = text_font->CalcTextSizeA(line * 0.9f, FLT_MAX, 0, status.c_str()).x;
    list->AddText(text_font, line * 0.9f, {wpos.x + wsize.x - pad_x - w, cy - line * 0.65f},
                  Col(status_color), status.c_str());
  }
  ImGui::End();
  PopFont();
  ImGui::PopStyleVar(g_pushed_vars);
  ImGui::PopStyleColor(g_pushed_colors);
  g_pushed_vars = g_pushed_colors = 0;
}

void Section(const char* text) {
  ImGui::Dummy({0, Px(10)});
  ImDrawList* list = ImGui::GetWindowDrawList();
  const ImVec2 p = ImGui::GetCursorScreenPos();
  const float size = Px(14);
  ImFont* bold = GetFont(Font::kBold);
  const float w = SpacedText(list, bold, size, p, Col(kGold), text, Px(2.6f));
  const float right = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
  const float y = p.y + size * 0.68f;
  if (right > p.x + w + Px(16)) {
    list->AddLine({p.x + w + Px(14), y}, {right, y}, Col(kGoldDim, 0.7f), Px(1.0f));
  }
  ImGui::Dummy({w, size * 1.4f});
  ImGui::Dummy({0, Px(2)});
}

bool Toggle(const char* id, bool* value) {
  const float h = Px(26), w = Px(52);
  const ImVec2 p = ImGui::GetCursorScreenPos();
  const bool pressed = ImGui::InvisibleButton(id, {w, h}, ImGuiButtonFlags_EnableNav);
  if (pressed) *value = !*value;
  const bool hot = ImGui::IsItemHovered() || NavFocused();
  const ImGuiID iid = ImGui::GetItemID();
  ImGuiStorage* storage = ImGui::GetStateStorage();
  float t = storage->GetFloat(iid, *value ? 1.0f : 0.0f);
  const float target = *value ? 1.0f : 0.0f;
  const float step = ImGui::GetIO().DeltaTime * 9.0f;
  t = t < target ? std::min(target, t + step) : std::max(target, t - step);
  storage->SetFloat(iid, t);

  ImDrawList* list = ImGui::GetWindowDrawList();
  const ImVec2 q{p.x + w, p.y + h};
  list->AddRectFilled(p, q, Col(Lerp(kNightHi, kGoldDim, t)), h * 0.5f);
  if (t > 0.01f) {
    list->AddRectFilledMultiColor({p.x + h * 0.5f, p.y}, {p.x + h * 0.5f + (w - h) * t, q.y},
                                  Col(kGold, t * 0.0f), Col(kGold, t * 0.55f), Col(kGold, t * 0.55f),
                                  Col(kGold, t * 0.0f));
  }
  list->AddRect(p, q, Col(hot ? kGoldBright : (*value ? kGold : kGoldDim)), h * 0.5f, 0,
                Px(hot ? 2.0f : 1.2f));
  const float r = h * 0.5f - Px(4);
  const ImVec2 knob{p.x + h * 0.5f + (w - h) * t, p.y + h * 0.5f};
  list->AddCircleFilled({knob.x, knob.y + Px(1)}, r, IM_COL32(0, 0, 0, 90));
  list->AddCircleFilled(knob, r, Col(Lerp(kMuted, kIvory, t)));
  return pressed;
}

bool Button(const char* label, ImVec2 size, ButtonKind kind, bool selected) {
  const char* end = ImGui::FindRenderedTextEnd(label);
  ImFont* bold = GetFont(Font::kBold);
  const float fs = TextSize() * (kind == ButtonKind::kPrimary ? 1.25f : 0.95f);
  const ImVec2 ts = bold->CalcTextSizeA(fs, FLT_MAX, 0, label, end);
  if (size.x <= 0) size.x = ts.x + Px(36);
  if (size.y <= 0) size.y = ts.y + Px(14);
  const ImVec2 p = ImGui::GetCursorScreenPos();
  const bool pressed = ImGui::InvisibleButton(label, size, ImGuiButtonFlags_EnableNav);
  const bool hot = ImGui::IsItemHovered() || NavFocused();
  const bool held = ImGui::IsItemActive();
  const bool disabled = (ImGui::GetItemFlags() & ImGuiItemFlags_Disabled) != 0;
  ImDrawList* list = ImGui::GetWindowDrawList();
  const ImVec2 q{p.x + size.x, p.y + size.y};
  ImVec4 text = kIvory;
  if (kind == ButtonKind::kPrimary) {
    const ImVec4 top = hot ? kGoldBright : kGold;
    const ImVec4 bottom = held ? kGoldDim : Lerp(kGoldDim, kGold, 0.45f);
    list->AddRectFilledMultiColor(p, q, Col(top), Col(top), Col(bottom), Col(bottom));
    list->AddRect(p, q, Col(hot ? kIvory : kGoldBright, 0.9f), 0, 0, Px(hot ? 2.0f : 1.0f));
    list->AddRect({p.x + Px(4), p.y + Px(4)}, {q.x - Px(4), q.y - Px(4)}, Col(kInk, 0.35f), 0, 0,
                  Px(1.0f));
    text = kInk;
  } else {
    list->AddRectFilled(p, q, Col(held ? kGoldDim : (hot ? kNightTop : kNightHi)), Px(3));
    const ImVec4 border = kind == ButtonKind::kDanger ? kCrimson
                          : selected                  ? kCrimson
                          : hot                       ? kGoldBright
                                                      : kGoldDim;
    list->AddRect(p, q, Col(border), Px(3), 0, Px(hot || selected ? 2.0f : 1.0f));
    if (selected) text = kGoldBright;
  }
  if (disabled) text.w *= 0.45f;
  list->AddText(bold, fs, {p.x + (size.x - ts.x) * 0.5f, p.y + (size.y - ts.y) * 0.5f}, Col(text),
                label, end);
  return pressed;
}

bool Segmented(const char* id, const char* left, const char* right, int* value, float width) {
  ImGui::PushID(id);
  const float half = (width - Px(8)) * 0.5f;
  bool changed = false;
  if (Button(left, {half, Px(40)}, ButtonKind::kNormal, *value == 0)) {
    changed = *value != 0;
    *value = 0;
  }
  ImGui::SameLine(0, Px(8));
  if (Button(right, {half, Px(40)}, ButtonKind::kNormal, *value == 1)) {
    changed = *value != 1;
    *value = 1;
  }
  ImGui::PopID();
  return changed;
}

void DrawGlyph(ImDrawList* list, ImVec2 c, float r, sf3::pad::Input input, bool dim) {
  using namespace sf3::pad;
  const float a = dim ? 0.45f : 1.0f;
  ImFont* bold = GetFont(Font::kBold);
  auto centered = [&](const char* text, float size, ImU32 color) {
    const ImVec2 ts = bold->CalcTextSizeA(size, FLT_MAX, 0, text);
    list->AddText(bold, size, {c.x - ts.x * 0.5f, c.y - ts.y * 0.52f}, color, text);
  };
  ImVec4 face;
  switch (input) {
    case kA: face = {0.42f, 0.78f, 0.33f, 1}; break;
    case kB: face = {0.90f, 0.32f, 0.28f, 1}; break;
    case kX: face = {0.33f, 0.56f, 0.95f, 1}; break;
    case kY: face = {0.95f, 0.78f, 0.22f, 1}; break;
    default: face = kIvory; break;
  }
  switch (input) {
    case kA:
    case kB:
    case kX:
    case kY:
      list->AddCircleFilled(c, r, Col({0.03f, 0.035f, 0.06f, 1}, a));
      list->AddCircle(c, r, Col(face, 0.85f * a), 0, std::max(1.0f, r * 0.12f));
      centered(Name(input), r * 1.25f, Col(face, a));
      break;
    case kLB:
    case kRB:
    case kLT:
    case kRT:
    case kStart:
    case kBack: {
      const float w = r * 1.45f, h = r * 0.82f;
      const bool trigger = input == kLT || input == kRT;
      list->AddRectFilled({c.x - w, c.y - h}, {c.x + w, c.y + h}, Col({0.03f, 0.035f, 0.06f, 1}, a),
                          trigger ? h * 0.9f : h * 0.45f);
      list->AddRect({c.x - w, c.y - h}, {c.x + w, c.y + h}, Col(kIvory, 0.6f * a),
                    trigger ? h * 0.9f : h * 0.45f, 0, std::max(1.0f, r * 0.09f));
      const char* text = input == kStart ? "START" : input == kBack ? "BACK" : Name(input);
      centered(text, input == kStart || input == kBack ? r * 0.62f : r * 0.95f, Col(kIvory, a));
      break;
    }
    case kLS:
    case kRS:
      list->AddCircleFilled(c, r, Col({0.03f, 0.035f, 0.06f, 1}, a));
      list->AddCircle(c, r, Col(kIvory, 0.6f * a), 0, std::max(1.0f, r * 0.09f));
      list->AddCircle(c, r * 0.68f, Col(kIvory, 0.35f * a), 0, std::max(1.0f, r * 0.07f));
      centered(input == kLS ? "L" : "R", r * 0.95f, Col(kIvory, a));
      break;
    case kUp:
    case kDown:
    case kLeft:
    case kRight: {
      const float t = r * 0.36f;  // half the arm's width
      const ImU32 base = Col(kIvory, 0.35f * a);
      list->AddRectFilled({c.x - t, c.y - r}, {c.x + t, c.y + r}, base, t * 0.4f);
      list->AddRectFilled({c.x - r, c.y - t}, {c.x + r, c.y + t}, base, t * 0.4f);
      const ImU32 lit = Col(kGoldBright, a);
      if (input == kUp) list->AddRectFilled({c.x - t, c.y - r}, {c.x + t, c.y - t}, lit, t * 0.4f);
      if (input == kDown) list->AddRectFilled({c.x - t, c.y + t}, {c.x + t, c.y + r}, lit, t * 0.4f);
      if (input == kLeft) list->AddRectFilled({c.x - r, c.y - t}, {c.x - t, c.y + t}, lit, t * 0.4f);
      if (input == kRight) list->AddRectFilled({c.x + t, c.y - t}, {c.x + r, c.y + t}, lit, t * 0.4f);
      break;
    }
    default:
      break;
  }
}

void Glyph(sf3::pad::Input input, bool dim) {
  using namespace sf3::pad;
  const float line = ImGui::GetFrameHeight();
  const float r = line * 0.42f;
  const bool wide = input == kLB || input == kRB || input == kLT || input == kRT ||
                    input == kStart || input == kBack;
  const ImVec2 p = ImGui::GetCursorScreenPos();
  const float w = wide ? r * 3.0f : r * 2.0f;
  DrawGlyph(ImGui::GetWindowDrawList(), {p.x + w * 0.5f, p.y + line * 0.5f}, r, input, dim);
  ImGui::Dummy({w, line});
}

void KeyCap(const char* text, bool dim) {
  ImFont* font = GetFont(Font::kText);
  const float line = ImGui::GetFrameHeight();
  const float fs = TextSize() * 0.9f;
  const ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0, text);
  const ImVec2 p = ImGui::GetCursorScreenPos();
  const float w = ts.x + Px(16);
  const float h = line * 0.82f;
  const float y = p.y + (line - h) * 0.5f;
  ImDrawList* list = ImGui::GetWindowDrawList();
  const float a = dim ? 0.45f : 1.0f;
  list->AddRectFilled({p.x, y}, {p.x + w, y + h}, Col({0.03f, 0.035f, 0.06f, 1}, a), Px(3));
  list->AddRectFilled({p.x, y + h - Px(3)}, {p.x + w, y + h}, Col(kGoldDim, 0.35f * a), Px(3));
  list->AddRect({p.x, y}, {p.x + w, y + h}, Col(kIvory, 0.45f * a), Px(3), 0, Px(1));
  list->AddText(font, fs, {p.x + Px(8), y + (h - ts.y) * 0.5f - Px(1)}, Col(kIvory, a), text);
  ImGui::Dummy({w, line});
}

void Explain(const char* text) {
  PushFont(Font::kText, 0.86f);
  ImGui::PushStyleColor(ImGuiCol_Text, kMuted);
  ImGui::PushTextWrapPos(0.0f);
  ImGui::TextUnformatted(text);
  ImGui::PopTextWrapPos();
  ImGui::PopStyleColor();
  PopFont();
}

}  // namespace sf3::ui

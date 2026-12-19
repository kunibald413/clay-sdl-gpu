#pragma once

#include "clay.h"
#include <stdarg.h>

/* ============================================================================
 * cui.h — reusable Clay immediate-mode UI primitives & containers
 * ----------------------------------------------------------------------------
 * Search any symbol below to jump directly to its implementation:
 *
 * [1] THEME & FRAME STATE
 *   - cui_theme             (palette struct: Panel, BtnIdle/Hover/Active/Dis, Border, Text)
 *   - cui_default_theme     (returns built-in default color palette)
 *   - cui_set_theme         (swaps active runtime theme in G_Cui)
 *   - cui_state             (global input & context-menu state struct: G_Cui)
 *   - cui_begin_frame       (updates mouse coords, click/release edges & resets hover)
 *
 * [2] BASIC PRIMITIVES & CONTROLS
 *   - cui_text              (single-style body text label)
 *   - cui_separator         (1px horizontal divider rule)
 *   - cui_image             (fixed-size image/texture quad)
 *   - cui_button            (click-on-release button with hover/active/disabled states)
 *   - cui_nav_item          (full-width sidebar navigation button with right-aligned tag)
 *   - cui_progress          (fixed-width progress bar with clamped fill)
 *   - cui_progress_grow     (full-width flex-grow progress bar with clamped fill)
 *   - cui_slider            (horizontal drag slider with optional step & readout)
 *   - cui_stepper           (integer [-][val][+] stepper with min/max clamping)
 *   - cui_checkbox          (toggleable checkbox with label)
 *   - cui_radio             (single radio option button)
 *   - cui_toggle            (pill on/off toggle switch with optional label)
 *   - cui_listbox           (vertical single-select item list)
 *   - cui_clear_input_events(resets single-frame keyboard & text input flags)
 *   - cui_text_input        (single-line editable text box with blinking caret)
 *
 * [3] TOAST NOTIFICATIONS
 *   - cui_toast             (pushes formatted message into 4-slot ring buffer)
 *   - cui_draw_toasts       (ticks timers & renders bottom-right toast stack)
 *
 * [4] OVERLAYS & CONTAINERS
 *   - cui_tooltip           (instant hover popup anchored below target element)
 *   - CUI_UI_MODAL          (dimming scrim + centered dialog block with close button)
 *   - cui_badge             (rounded status pill tag with custom fill & border)
 *   - CUI_CARD              (titled, bordered container block)
 *   - cui_tabs              (horizontal tab strip with active bottom underline)
 *   - cui_combo             (dropdown selector with auto-managed popup & scroll cap)
 *   - cui_open_context      (opens cursor-anchored context menu at X, Y)
 *   - CUI_CONTEXT_MENU      (floating popup menu block, auto-closes on outside click)
 *   - cui_menu_item         (clickable row item inside CUI_CONTEXT_MENU)
 *
 * [5] TABLES, SECTIONS & SCROLLING
 *   - cui_column            (column header & width definition struct for data tables)
 *   - cui_table_begin       (opens bordered data table & renders header row)
 *   - cui_table_row         (renders alternating/selectable row & returns click edge)
 *   - cui_table_end         (closes open data table element)
 *   - cui_collapsible_begin (renders toggleable header bar & opens body if expanded)
 *   - cui_collapsible_end   (closes open collapsible body element)
 *   - CUI_COLLAPSIBLE       (scoped block macro wrapping collapsible_begin/end)
 *   - cui_scroll_begin      (opens vertical clipped scroll container)
 *   - cui_scroll_end        (closes scroll container & renders draggable thumb)
 *   - CUI_SCROLL            (scoped block macro wrapping scroll_begin/end)
 *   - cui_split_begin       (opens split container & first pane with draggable divider)
 *   - cui_split_next        (closes first pane, renders divider, & opens second pane)
 *   - cui_split_end         (closes second pane & outer split container)
 *   - CUI_SPLIT             (scoped block macro wrapping split_begin/end)

 * ============================================================================ */


#include <stdarg.h>
#include <stdio.h>

#ifndef CUI_SNPRINTF
#define CUI_SNPRINTF snprintf
#endif

#ifndef CUI_VSNPRINTF
#define CUI_VSNPRINTF vsnprintf
#endif

#ifndef CUI_FONT_ID
#define CUI_FONT_ID 0
#endif

// ============================================================================
// 1. THEME PALETTE & PUBLIC STATE
// ============================================================================

typedef struct cui_theme {
    Clay_Color Panel;
    Clay_Color BtnIdle;
    Clay_Color BtnHover;
    Clay_Color BtnActive;
    Clay_Color BtnDis;
    Clay_Color Border;
    Clay_Color Text;
    Clay_Color TextMuted;
} cui_theme;

#define CUI_COL_PANEL_DEFAULT       (Clay_Color){  24,  22,  20, 215 }
#define CUI_COL_BTN_IDLE_DEFAULT    (Clay_Color){  58,  52,  44, 235 }
#define CUI_COL_BTN_HOVER_DEFAULT   (Clay_Color){  95,  85,  70, 240 }
#define CUI_COL_BTN_ACTIVE_DEFAULT  (Clay_Color){ 165, 125,  48, 255 }
#define CUI_COL_BTN_DIS_DEFAULT     (Clay_Color){  35,  33,  30, 200 }
#define CUI_COL_BORDER_DEFAULT      (Clay_Color){ 130, 115,  90, 255 }
#define CUI_COL_TEXT_DEFAULT        (Clay_Color){ 245, 235, 210, 255 }
#define CUI_COL_TEXT_MUTED_DEFAULT  (Clay_Color){ 120, 115, 105, 255 }

static inline Clay_Color cui_alpha(Clay_Color Col, float Alpha) {
    Col.a = Alpha;
    return Col;
}

#define CUI_COL_POPUP cui_alpha(CUI_COL_PANEL, 248.0f)


static inline cui_theme cui_default_theme(void) {
    return (cui_theme){
        .Panel     = CUI_COL_PANEL_DEFAULT,
        .BtnIdle   = CUI_COL_BTN_IDLE_DEFAULT,
        .BtnHover  = CUI_COL_BTN_HOVER_DEFAULT,
        .BtnActive = CUI_COL_BTN_ACTIVE_DEFAULT,
        .BtnDis    = CUI_COL_BTN_DIS_DEFAULT,
        .Border    = CUI_COL_BORDER_DEFAULT,
        .Text      = CUI_COL_TEXT_DEFAULT,
        .TextMuted = CUI_COL_TEXT_MUTED_DEFAULT
    };
}

#define CUI_MAX_SPLIT_NESTING 8

typedef struct cui_state {
    float MouseX, MouseY;
    bool MouseDown;
    bool MouseReleased;
    bool KeyEscape; // Set true on SDLK_ESCAPE press (reset each frame or after consuming)
    uint32_t ActiveId;
    uint32_t OpenComboId;
    bool AnyHovered;

    // context menu state
    bool CtxOpen;
    float CtxX, CtxY;

    // split pane nesting stack
    struct {
        uint32_t Id;
        bool Vertical;
    } Splits[CUI_MAX_SPLIT_NESTING];
    int SplitDepth;

    // single-line text input state (feed from SDL events each frame)
    uint32_t FocusedInputId;
    int CaretPos;
    float CaretBlinkSec;
    char TextInputBuf[64];
    int TextInputLen;
    bool KeyBackspace, KeyDelete, KeyLeft, KeyRight, KeyHome, KeyEnd, KeyEnter;

    cui_theme Theme;
} cui_state;


static cui_state G_Cui = {
    .Theme = {
        .Panel     = CUI_COL_PANEL_DEFAULT,
        .BtnIdle   = CUI_COL_BTN_IDLE_DEFAULT,
        .BtnHover  = CUI_COL_BTN_HOVER_DEFAULT,
        .BtnActive = CUI_COL_BTN_ACTIVE_DEFAULT,
        .BtnDis    = CUI_COL_BTN_DIS_DEFAULT,
        .Border    = CUI_COL_BORDER_DEFAULT,
        .Text      = CUI_COL_TEXT_DEFAULT,
        .TextMuted = CUI_COL_TEXT_MUTED_DEFAULT
    }
};

// Public setter: call at startup or runtime to swap themes
static inline void cui_set_theme(cui_theme Theme) {
    G_Cui.Theme = Theme;
}


#define CUI_COL_PANEL       (G_Cui.Theme.Panel)
#define CUI_COL_BTN_IDLE    (G_Cui.Theme.BtnIdle)
#define CUI_COL_BTN_HOVER   (G_Cui.Theme.BtnHover)
#define CUI_COL_BTN_ACTIVE  (G_Cui.Theme.BtnActive)
#define CUI_COL_BTN_DIS     (G_Cui.Theme.BtnDis)
#define CUI_COL_BORDER      (G_Cui.Theme.Border)
#define CUI_COL_TEXT        (G_Cui.Theme.Text)
#define CUI_COL_TEXT_MUTED  (G_Cui.Theme.TextMuted)



static inline void cui_begin_frame(float MouseX, float MouseY, bool MouseDown, bool MouseReleased) {
    G_Cui.MouseX = MouseX;
    G_Cui.MouseY = MouseY;
    G_Cui.MouseDown = MouseDown;
    G_Cui.MouseReleased = MouseReleased;
    G_Cui.AnyHovered = false;
    if (!MouseDown && !MouseReleased) G_Cui.ActiveId = 0;
}




static inline void cui_text(Clay_String Str) {
    CLAY_TEXT(Str, CLAY_TEXT_CONFIG({ .fontId = CUI_FONT_ID, .fontSize = 13, .textColor = CUI_COL_TEXT }));
}

static inline void cui_separator(void) {
    CLAY_AUTO_ID({
        .layout = { .sizing = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_FIXED(1) } },
        .backgroundColor = CUI_COL_BORDER
    }) {}
}

static inline void cui_image(Clay_ElementId Id, void *ImageData, float W, float H) {
    if (!ImageData) return;
    CLAY(Id, {
        .layout = { .sizing = { .width = CLAY_SIZING_FIXED(W), .height = CLAY_SIZING_FIXED(H) } },
        .image = { .imageData = ImageData }
    }) {}
}

static inline bool cui_button(Clay_ElementId Id, Clay_String Label, bool Disabled) {
    bool Over = !Disabled && Clay_PointerOver(Id);
    if (Over) G_Cui.AnyHovered = true;

    if (Over && G_Cui.MouseDown && G_Cui.ActiveId == 0) {
        G_Cui.ActiveId = Id.id;
    }
    bool Active = !Disabled && (G_Cui.ActiveId == Id.id);
    bool Clicked = !Disabled && Over && Active && G_Cui.MouseReleased;

    Clay_Color Bg = Disabled ? CUI_COL_BTN_DIS
                  : Active   ? CUI_COL_BTN_ACTIVE
                  : Over     ? CUI_COL_BTN_HOVER
                             : CUI_COL_BTN_IDLE;

    Clay_Color Fg = Disabled ? CUI_COL_TEXT_MUTED
                             : CUI_COL_TEXT;

    CLAY(Id, {
        .layout = {
            .padding = { .left = 10, .right = 10, .top = 4, .bottom = 4 },
            .childAlignment = { .x = CLAY_ALIGN_X_CENTER, .y = CLAY_ALIGN_Y_CENTER }
        },
        .backgroundColor = Bg,
        .cornerRadius = CLAY_CORNER_RADIUS(4),
        .border = { .width = { 1, 1, 1, 1, 0 }, .color = CUI_COL_BORDER  }
    }) {
        CLAY_TEXT(Label, CLAY_TEXT_CONFIG({
            .fontId = CUI_FONT_ID,
            .fontSize = 18,
            .textColor = Fg
        }));
    }
    return Clicked;
}


// Full-width sidebar navigation button with right-aligned tag (e.g., level or badge text)
static inline bool cui_nav_item(Clay_ElementId Id, Clay_String Label, Clay_String Tag, bool Selected) {
    bool Over = Clay_PointerOver(Id);
    if (Over) G_Cui.AnyHovered = true;
    if (Over && G_Cui.MouseDown && G_Cui.ActiveId == 0) G_Cui.ActiveId = Id.id;
    bool Clicked = Over && G_Cui.ActiveId == Id.id && G_Cui.MouseReleased;

    Clay_Color Bg = Selected ? CUI_COL_BTN_ACTIVE
                  : Over     ? CUI_COL_BTN_HOVER
                             : CUI_COL_BTN_IDLE;

    Clay_ElementId LblBoxId = Clay__HashStringWithOffset(CLAY_STRING("LblBox"), 0, Id.id);

    CLAY(Id, {
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0) },
            .layoutDirection = CLAY_LEFT_TO_RIGHT,
            .padding = { .left = 10, .right = 8, .top = 7, .bottom = 7 },
            .childAlignment = { .y = CLAY_ALIGN_Y_CENTER }
        },
        .backgroundColor = Bg,
        .cornerRadius = CLAY_CORNER_RADIUS(4),
        .border = {
            .width = { .left = Selected ? 3 : 1, .right = 1, .top = 1, .bottom = 1 },
            .color = CUI_COL_BORDER
        }
    }) {
        CLAY(LblBoxId, { .layout = { .sizing = { .width = CLAY_SIZING_GROW(0) } } }) {
            CLAY_TEXT(Label, CLAY_TEXT_CONFIG({
                .fontId = CUI_FONT_ID,
                .fontSize = 16,
                .textColor = CUI_COL_TEXT
            }));
        }
        if (Tag.length > 0 && Tag.chars) {
            CLAY_TEXT(Tag, CLAY_TEXT_CONFIG({
                .fontId = CUI_FONT_ID,
                .fontSize = 14,
                .textColor = Selected ? CUI_COL_TEXT : CUI_COL_TEXT_MUTED
            }));
        }
    }
    return Clicked;
}




static inline bool cui_segmented(Clay_ElementId GroupId, const Clay_String *Labels, int Count, int *Selected) {
    bool Changed = false;
    CLAY(GroupId, {
        .layout = { .layoutDirection = CLAY_LEFT_TO_RIGHT, .childGap = 2 }
    }) {
        for (int i = 0; i < Count; i++) {
            Clay_ElementId SegId = CLAY_IDI_LOCAL("Seg", i);
            bool IsSel = (*Selected == i);
            bool Over = Clay_PointerOver(SegId);
            if (Over) G_Cui.AnyHovered = true;

            if (Over && G_Cui.MouseDown && G_Cui.ActiveId == 0) G_Cui.ActiveId = SegId.id;
            if (Over && G_Cui.ActiveId == SegId.id && G_Cui.MouseReleased) {
                if (*Selected != i) { *Selected = i; Changed = true; }
            }

            Clay_Color Bg = IsSel ? CUI_COL_BTN_ACTIVE
                          : Over  ? CUI_COL_BTN_HOVER
                                  : CUI_COL_BTN_IDLE;

            CLAY(SegId, {
                .layout = { .padding = { .left = 8, .right = 8, .top = 4, .bottom = 4 } },
                .backgroundColor = Bg,
                .cornerRadius = CLAY_CORNER_RADIUS(3),
                .border = { .width = { 1, 1, 1, 1, 0 }, .color = CUI_COL_BORDER }
            }) {
                CLAY_TEXT(Labels[i], CLAY_TEXT_CONFIG({
                    .fontId = CUI_FONT_ID,
                    .fontSize = 16,
                    .textColor = CUI_COL_TEXT
                }));
            }
        }
    }
    return Changed;
}

static inline void cui_progress(Clay_ElementId Id, float Pct01, float WidthPx, Clay_Color FillColor) {
    if (Pct01 < 0.0f) Pct01 = 0.0f;
    if (Pct01 > 1.0f) Pct01 = 1.0f;

    CLAY(Id, {
        .layout = {
            .sizing = { .width = CLAY_SIZING_FIXED(WidthPx), .height = CLAY_SIZING_FIXED(14) },
            .padding = CLAY_PADDING_ALL(2)
        },
        .backgroundColor = CUI_COL_PANEL,
        .cornerRadius = CLAY_CORNER_RADIUS(3),
        .border = { .width = { 1, 1, 1, 1, 0 }, .color = CUI_COL_BORDER  }
    }) {
        CLAY(CLAY_ID_LOCAL("Fill"), {
            .layout = { .sizing = { .width = CLAY_SIZING_PERCENT(Pct01), .height = CLAY_SIZING_GROW(0) } },
            .backgroundColor = FillColor,
            .cornerRadius = CLAY_CORNER_RADIUS(2)
        }) {}
    }
}


// Full-width progress bar that expands to fill its parent container
static inline void cui_progress_grow(Clay_ElementId Id, float Pct01, float HeightPx, Clay_Color FillColor) {
    if (Pct01 < 0.0f) Pct01 = 0.0f;
    if (Pct01 > 1.0f) Pct01 = 1.0f;

    Clay_ElementId FillId = Clay__HashStringWithOffset(CLAY_STRING("Fill"), 0, Id.id);

    CLAY(Id, {
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_FIXED(HeightPx) },
            .padding = CLAY_PADDING_ALL(2)
        },
        .backgroundColor = CUI_COL_PANEL,
        .cornerRadius = CLAY_CORNER_RADIUS(3),
        .border = { .width = { 1, 1, 1, 1, 0 }, .color = CUI_COL_BORDER }
    }) {
        CLAY(FillId, {
            .layout = { .sizing = { .width = CLAY_SIZING_PERCENT(Pct01), .height = CLAY_SIZING_GROW(0) } },
            .backgroundColor = FillColor,
            .cornerRadius = CLAY_CORNER_RADIUS(2)
        }) {}
    }
}




// Horizontal drag slider; edits *Value in place within [MinVal, MaxVal] (Step <= 0 for continuous).
// Pass ShowValue = true to display the formatted numeric readout centered over the track.
static inline bool cui_slider(
    Clay_ElementId Id,
    float *Value,
    float MinVal,
    float MaxVal,
    float Step,
    bool ShowValue
) {
    if (!Value) return false;

    if (MaxVal < MinVal) {
        float Tmp = MinVal;
        MinVal = MaxVal;
        MaxVal = Tmp;
    }

    float Clamped = *Value;
    if (Clamped < MinVal) Clamped = MinVal;
    if (Clamped > MaxVal) Clamped = MaxVal;

    bool Over = Clay_PointerOver(Id);
    if (Over) G_Cui.AnyHovered = true;
    if (Over && G_Cui.MouseDown && G_Cui.ActiveId == 0) {
        G_Cui.ActiveId = Id.id;
    }

    bool Dragging = (G_Cui.ActiveId == Id.id) && G_Cui.MouseDown;
    if (Dragging) {
        G_Cui.AnyHovered = true;
        Clay_ElementData Box = Clay_GetElementData(Id);
        if (Box.found && Box.boundingBox.width > 0.0f) {
            float Ratio = (G_Cui.MouseX - Box.boundingBox.x) / Box.boundingBox.width;
            if (Ratio < 0.0f) Ratio = 0.0f;
            if (Ratio > 1.0f) Ratio = 1.0f;

            Clamped = MinVal + (MaxVal - MinVal) * Ratio;
            if (Step > 0.0f) {
                float Steps = (Clamped - MinVal) / Step;
                float Rounded = (float)((int)(Steps + (Steps >= 0.0f ? 0.5f : -0.5f)));
                Clamped = MinVal + Rounded * Step;
            }
            if (Clamped < MinVal) Clamped = MinVal;
            if (Clamped > MaxVal) Clamped = MaxVal;
        }
    }

    float Range = MaxVal - MinVal;
    float Pct01 = Range > 0.0f ? (Clamped - MinVal) / Range : 0.0f;
    if (Pct01 < 0.0f) Pct01 = 0.0f;
    if (Pct01 > 1.0f) Pct01 = 1.0f;

    Clay_ElementId FillId = Clay__HashStringWithOffset(CLAY_STRING("Fill"), 0, Id.id);

    CLAY(Id, {
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_FIXED(20) },
            .padding = CLAY_PADDING_ALL(2),
            .childAlignment = { .y = CLAY_ALIGN_Y_CENTER }
        },
        .backgroundColor = CUI_COL_PANEL,
        .cornerRadius = CLAY_CORNER_RADIUS(4),
        .border = {
            .width = { 1, 1, 1, 1, 0 },
            .color = (Dragging || Over) ? CUI_COL_TEXT : CUI_COL_BORDER
        }
    }) {
        // Filled track
        CLAY(FillId, {
            .layout = { .sizing = { .width = CLAY_SIZING_PERCENT(Pct01), .height = CLAY_SIZING_GROW(0) } },
            .backgroundColor = Dragging ? CUI_COL_BTN_ACTIVE : (Over ? CUI_COL_BTN_HOVER : CUI_COL_BTN_ACTIVE),
            .cornerRadius = CLAY_CORNER_RADIUS(2)
        }) {}

        // Centered numeric readout (floats over the bar without blocking pointer drags)
        if (ShowValue) {
            static char ValBuf[32];
            int Decimals = (Step >= 1.0f || (Step <= 0.0f && Range > 10.0f)) ? 0
                         : (Step >= 0.1f || (Step <= 0.0f && Range > 1.0f))  ? 1
                                                                             : 2;
            int Len = CUI_SNPRINTF(ValBuf, sizeof(ValBuf), "%.*f", Decimals, (double)Clamped);
            Clay_ElementId ValId = Clay__HashStringWithOffset(CLAY_STRING("Val"), 0, Id.id);

            CLAY(ValId, {
                .layout = { .sizing = { .width = CLAY_SIZING_FIT(0), .height = CLAY_SIZING_FIT(0) } },
                .floating = {
                    .attachTo = CLAY_ATTACH_TO_ELEMENT_WITH_ID,
                    .parentId = Id.id,
                    .attachPoints = {
                        .element = CLAY_ATTACH_POINT_CENTER_CENTER,
                        .parent  = CLAY_ATTACH_POINT_CENTER_CENTER
                    },
                    .pointerCaptureMode = CLAY_POINTER_CAPTURE_MODE_PASSTHROUGH,
                    .zIndex = 5
                }
            }) {
                CLAY_TEXT(((Clay_String){ .chars = ValBuf, .length = Len }), CLAY_TEXT_CONFIG({
                    .fontId = CUI_FONT_ID,
                    .fontSize = 14,
                    .textColor = CUI_COL_TEXT
                }));
            }
        }
    }

    bool Changed = (Clamped != *Value);
    *Value = Clamped;
    return Changed;
}



// Unified bordered integer stepper: [ - | Value | + ]
// Edits *Value in place within [MinVal, MaxVal] by Step (defaults to 1 if Step <= 0).
// Returns true on the frame *Value changes.
static inline bool cui_stepper(
    Clay_ElementId Id,
    int32_t *Value,
    int32_t MinVal,
    int32_t MaxVal,
    int32_t Step,
    bool Disabled
) {
    if (!Value) return false;

    if (MaxVal < MinVal) {
        int32_t Tmp = MinVal;
        MinVal = MaxVal;
        MaxVal = Tmp;
    }
    if (Step <= 0) Step = 1;

    int32_t Before = *Value;
    int32_t Clamped = *Value;
    if (Clamped < MinVal) Clamped = MinVal;
    if (Clamped > MaxVal) Clamped = MaxVal;

    Clay_ElementId MinusId = Clay__HashStringWithOffset(CLAY_STRING("Minus"), 0, Id.id);
    Clay_ElementId ValueId = Clay__HashStringWithOffset(CLAY_STRING("Value"), 0, Id.id);
    Clay_ElementId PlusId  = Clay__HashStringWithOffset(CLAY_STRING("Plus"),  0, Id.id);

    bool CanDec = !Disabled && (Clamped > MinVal);
    bool CanInc = !Disabled && (Clamped < MaxVal);

    bool MinusOver = CanDec && Clay_PointerOver(MinusId);
    bool PlusOver  = CanInc && Clay_PointerOver(PlusId);
    if (MinusOver || PlusOver) G_Cui.AnyHovered = true;

    if (MinusOver && G_Cui.MouseDown && G_Cui.ActiveId == 0) G_Cui.ActiveId = MinusId.id;
    if (PlusOver  && G_Cui.MouseDown && G_Cui.ActiveId == 0) G_Cui.ActiveId = PlusId.id;

    bool MinusActive  = CanDec && (G_Cui.ActiveId == MinusId.id);
    bool PlusActive   = CanInc && (G_Cui.ActiveId == PlusId.id);
    bool MinusClicked = MinusOver && MinusActive && G_Cui.MouseReleased;
    bool PlusClicked  = PlusOver  && PlusActive  && G_Cui.MouseReleased;

    int64_t Next = (int64_t)Clamped;
    if (MinusClicked) Next -= Step;
    if (PlusClicked)  Next += Step;
    Clamped = (int32_t)(Next < MinVal ? MinVal : Next > MaxVal ? MaxVal : Next);

    Clay_Color MinusBg = !CanDec     ? CUI_COL_BTN_DIS
                       : MinusActive ? CUI_COL_BTN_ACTIVE
                       : MinusOver   ? CUI_COL_BTN_HOVER
                                     : CUI_COL_BTN_IDLE;

    Clay_Color PlusBg  = !CanInc     ? CUI_COL_BTN_DIS
                       : PlusActive  ? CUI_COL_BTN_ACTIVE
                       : PlusOver    ? CUI_COL_BTN_HOVER
                                     : CUI_COL_BTN_IDLE;

    static char NumBuf[16][24];
    static uint32_t NumSlot = 0;
    char *Buf = NumBuf[NumSlot++ & 15];
    int Len = CUI_SNPRINTF(Buf, 24, "%d", (int)Clamped);

    const float R = 4.0f;

    CLAY(Id, {
        .layout = {
            .sizing = { .width = CLAY_SIZING_FIT(0, 0), .height = CLAY_SIZING_FIT(0, 0) },
            .childGap = 0,
            .layoutDirection = CLAY_LEFT_TO_RIGHT
        },
        .cornerRadius = CLAY_CORNER_RADIUS(R),
        .border = { .width = { 1, 1, 1, 1, 0 }, .color = CUI_COL_BORDER }
    }) {
        // Minus button (left cap)
        CLAY(MinusId, {
            .layout = {
                .sizing = { .width = CLAY_SIZING_FIXED(30), .height = CLAY_SIZING_GROW(0) },
                .padding = { .top = 4, .bottom = 4 },
                .childAlignment = { .x = CLAY_ALIGN_X_CENTER, .y = CLAY_ALIGN_Y_CENTER }
            },
            .backgroundColor = MinusBg,
            .cornerRadius = { .topLeft = R, .bottomLeft = R }
        }) {
            CLAY_TEXT(CLAY_STRING("-"), CLAY_TEXT_CONFIG({
                .fontId = CUI_FONT_ID,
                .fontSize = 18,
                .textColor = CanDec ? CUI_COL_TEXT : CUI_COL_TEXT_MUTED
            }));
        }

        // Value display well (center with left/right divider lines)
        CLAY(ValueId, {
            .layout = {
                .sizing = { .width = CLAY_SIZING_FIT(46, 0), .height = CLAY_SIZING_GROW(0) },
                .padding = { .left = 8, .right = 8, .top = 4, .bottom = 4 },
                .childAlignment = { .x = CLAY_ALIGN_X_CENTER, .y = CLAY_ALIGN_Y_CENTER }
            },
            .backgroundColor = CUI_COL_PANEL,
            .border = { .width = { .left = 1, .right = 1 }, .color = CUI_COL_BORDER }
        }) {
            CLAY_TEXT(((Clay_String){ .chars = Buf, .length = Len }), CLAY_TEXT_CONFIG({
                .fontId = CUI_FONT_ID,
                .fontSize = 16,
                .textColor = Disabled ? CUI_COL_TEXT_MUTED : CUI_COL_TEXT,
                .textAlignment = CLAY_TEXT_ALIGN_CENTER
            }));
        }

        // Plus button (right cap)
        CLAY(PlusId, {
            .layout = {
                .sizing = { .width = CLAY_SIZING_FIXED(30), .height = CLAY_SIZING_GROW(0) },
                .padding = { .top = 4, .bottom = 4 },
                .childAlignment = { .x = CLAY_ALIGN_X_CENTER, .y = CLAY_ALIGN_Y_CENTER }
            },
            .backgroundColor = PlusBg,
            .cornerRadius = { .topRight = R, .bottomRight = R }
        }) {
            CLAY_TEXT(CLAY_STRING("+"), CLAY_TEXT_CONFIG({
                .fontId = CUI_FONT_ID,
                .fontSize = 18,
                .textColor = CanInc ? CUI_COL_TEXT : CUI_COL_TEXT_MUTED
            }));
        }
    }

    *Value = Clamped;
    return !Disabled && (*Value != Before);
}







// TOAST NOTIFICATIONS

#define CUI_MAX_TOASTS 4

typedef struct md_toast_data {
    char Text[128];
    int Len;
    float RemainingSec;
    Clay_Color Accent;
} md_toast_data;

static md_toast_data G_CUI_Toasts[CUI_MAX_TOASTS] = {0};
static int G_CUI_ToastCount = 0;

// Call anywhere in sim or ui: md_ui_toast((Clay_Color){165,125,48,255}, 4.0f, "Bought Shack (-250g)");
void cui_toast(Clay_Color Accent, float DurationSec, const char *Fmt, ...) {
    if (G_CUI_ToastCount >= CUI_MAX_TOASTS) {
        for (int i = 1; i < CUI_MAX_TOASTS; i++) G_CUI_Toasts[i - 1] = G_CUI_Toasts[i];
        G_CUI_ToastCount = CUI_MAX_TOASTS - 1;
    }
    md_toast_data *T = &G_CUI_Toasts[G_CUI_ToastCount++];
    va_list Ap;
    va_start(Ap, Fmt);
    int Written = CUI_VSNPRINTF(T->Text, sizeof(T->Text), Fmt, Ap);
    va_end(Ap);
    if (Written < 0) Written = 0;
    if (Written >= (int)sizeof(T->Text)) Written = (int)sizeof(T->Text) - 1;
    T->Len = Written;
    T->RemainingSec = DurationSec;
    T->Accent = Accent;
}

// internal: tick timers and draw active toasts in bottom-right corner
static inline void cui_draw_toasts(float Dt) {
    int Write = 0;
    for (int i = 0; i < G_CUI_ToastCount; i++) {
        G_CUI_Toasts[i].RemainingSec -= Dt;
        if (G_CUI_Toasts[i].RemainingSec > 0.0f) G_CUI_Toasts[Write++] = G_CUI_Toasts[i];
    }
    G_CUI_ToastCount = Write;
    if (G_CUI_ToastCount == 0) return;

    CLAY(CLAY_ID("ToastLayer"), {
        .layout = {
            .layoutDirection = CLAY_TOP_TO_BOTTOM,
            .childGap = 6,
            .childAlignment = { .x = CLAY_ALIGN_X_RIGHT }
        },
        .floating = {
            .attachTo = CLAY_ATTACH_TO_ROOT,
            .attachPoints = { 
                .element = CLAY_ATTACH_POINT_RIGHT_BOTTOM, 
                .parent = CLAY_ATTACH_POINT_RIGHT_BOTTOM 
            },
            .offset = { -14.0f, -14.0f },
            .zIndex = 50,
            .pointerCaptureMode = CLAY_POINTER_CAPTURE_MODE_PASSTHROUGH
        }
    }) {
        for (int i = 0; i < G_CUI_ToastCount; i++) {
            CLAY(CLAY_IDI_LOCAL("Toast", i), {
                .backgroundColor = CUI_COL_PANEL,
                .cornerRadius = CLAY_CORNER_RADIUS(4),
                .border = { .width = { .left = 4, .right = 1, .top = 1, .bottom = 1 }, .color = G_CUI_Toasts[i].Accent },
                .layout = { .padding = { .left = 10, .right = 12, .top = 6, .bottom = 6 } }
            }) {
                Clay_String Str = { .chars = G_CUI_Toasts[i].Text, .length = G_CUI_Toasts[i].Len };
                CLAY_TEXT(Str, CLAY_TEXT_CONFIG({ .fontId = CUI_FONT_ID, .fontSize = 16, .textColor = CUI_COL_TEXT }));
            }
        }
    }
}



// OVERLAYS & CONTAINERS (tooltip, modal, badge, card, tabs, context menu)

static inline void cui_tooltip(Clay_ElementId AnchorId, Clay_String Text) {
    if (!Clay_PointerOver(AnchorId)) return;
    CLAY(CLAY_ID_LOCAL("Tip"), {
        .backgroundColor = CUI_COL_POPUP,
        .cornerRadius = CLAY_CORNER_RADIUS(4),
        .border = { .width = { 1, 1, 1, 1, 0 }, .color = CUI_COL_BORDER },
        .layout = { .padding = { .left = 8, .right = 8, .top = 4, .bottom = 4 } },
        .floating = {
            .attachTo = CLAY_ATTACH_TO_ELEMENT_WITH_ID,
            .parentId = AnchorId.id,
            .attachPoints = { .element = CLAY_ATTACH_POINT_LEFT_TOP, .parent = CLAY_ATTACH_POINT_LEFT_BOTTOM },
            .offset = { 0.0f, 4.0f },
            .zIndex = 60,
            .pointerCaptureMode = CLAY_POINTER_CAPTURE_MODE_PASSTHROUGH
        }
    }) {
        CLAY_TEXT(Text, CLAY_TEXT_CONFIG({ .fontId = CUI_FONT_ID, .fontSize = 15, .textColor = CUI_COL_TEXT }));
    }
}





// helper that renders the scrim, dialog frame, and title bar, returning true if open
static inline bool cui__modal_header(Clay_ElementId Id, Clay_String Title, bool *Open) {
    if (!Open || !*Open) return false;
    G_Cui.AnyHovered = true;

    Clay_ElementId HeaderId = Clay__HashStringWithOffset(CLAY_STRING("Header"), 0, Id.id);
    Clay_ElementId TitleId  = Clay__HashStringWithOffset(CLAY_STRING("Title"),  0, Id.id);
    Clay_ElementId CloseId  = Clay__HashStringWithOffset(CLAY_STRING("Close"),  0, Id.id);
    Clay_ElementId RuleId   = Clay__HashStringWithOffset(CLAY_STRING("Rule"),   0, Id.id);

    CLAY(HeaderId, {
        .layout = { .sizing = { .width = CLAY_SIZING_GROW(0) }, .childAlignment = { .y = CLAY_ALIGN_Y_CENTER } }
    }) {
        CLAY(TitleId, { .layout = { .sizing = { .width = CLAY_SIZING_GROW(0) } } }) {
            CLAY_TEXT(Title, CLAY_TEXT_CONFIG({ .fontId = CUI_FONT_ID, .fontSize = 22, .textColor = CUI_COL_TEXT }));
        }
        if (cui_button(CloseId, CLAY_STRING("X"), false)) *Open = false;
    }

    CLAY(RuleId, {
        .layout = { .sizing = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_FIXED(1) } },
        .backgroundColor = CUI_COL_BORDER
    }) {}

    return *Open;
}


static inline bool cui__modal_begin(Clay_ElementId Id, Clay_String Title, float WidthPx, bool *Open) {
    if (!Open || !*Open) return false;

    Clay_ElementId DialogId = Clay__HashStringWithOffset(CLAY_STRING("Dialog"), 0, Id.id);

    // Dismiss on Escape or click on the dark scrim outside the dialog box
    bool ClickedOutside = G_Cui.MouseReleased && Clay_PointerOver(Id) && !Clay_PointerOver(DialogId);
    if (G_Cui.KeyEscape || ClickedOutside) {
        G_Cui.KeyEscape = false;
        *Open = false;
        return false;
    }

    G_Cui.AnyHovered = true;

    Clay__OpenElementWithId(Id);
    Clay__ConfigureOpenElement((Clay_ElementDeclaration){
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_GROW(0) },
            .childAlignment = { .x = CLAY_ALIGN_X_CENTER, .y = CLAY_ALIGN_Y_CENTER }
        },
        .backgroundColor = { 0, 0, 0, 150 },
        .floating = {
            .attachTo = CLAY_ATTACH_TO_ROOT,
            .attachPoints = { .element = CLAY_ATTACH_POINT_LEFT_TOP, .parent = CLAY_ATTACH_POINT_LEFT_TOP },
            .zIndex = 100
        }
    });

    Clay__OpenElementWithId(DialogId);
    Clay__ConfigureOpenElement((Clay_ElementDeclaration){
        .layout = {
            .sizing = { .width = CLAY_SIZING_FIXED(WidthPx > 0 ? WidthPx : 420.0f), .height = CLAY_SIZING_FIT(0, 0) },
            .padding = CLAY_PADDING_ALL(16),
            .childGap = 12,
            .layoutDirection = CLAY_TOP_TO_BOTTOM
        },
        .backgroundColor = CUI_COL_POPUP,
        .cornerRadius = CLAY_CORNER_RADIUS(6),
        .border = { .width = { 1, 1, 1, 1, 0 }, .color = CUI_COL_BORDER }
    });

    if (!cui__modal_header(Id, Title, Open)) {
        Clay__CloseElement(); // close Dialog
        Clay__CloseElement(); // close Scrim
        return false;
    }
    return true;
}


static inline void cui__modal_end(void) {
    Clay__CloseElement(); // close Dialog
    Clay__CloseElement(); // close Scrim
}

#define CUI_UI_MODAL(Id, Title, WidthPx, OpenPtr) \
    for (int cui__once = cui__modal_begin((Id), (Title), (WidthPx), (OpenPtr)); \
         cui__once; \
         cui__once = 0, cui__modal_end())



// pill tag with tinted fill and border
static inline void cui_badge(Clay_ElementId Id, Clay_String Text, Clay_Color Bg, Clay_Color Border) {
    CLAY(Id, {
        .backgroundColor = Bg,
        .cornerRadius = CLAY_CORNER_RADIUS(10),
        .border = { .width = { 1, 1, 1, 1, 0 }, .color = Border },
        .layout = { .padding = { .left = 8, .right = 8, .top = 2, .bottom = 2 } }
    }) {
        CLAY_TEXT(Text, CLAY_TEXT_CONFIG({ .fontId = CUI_FONT_ID, .fontSize = 14, .textColor = CUI_COL_TEXT }));
    }
}




static inline bool cui__card_begin(Clay_ElementId Id, Clay_String Title, float WidthPx) {
    G_Cui.AnyHovered = G_Cui.AnyHovered || Clay_PointerOver(Id);

    Clay__OpenElementWithId(Id);
    Clay__ConfigureOpenElement((Clay_ElementDeclaration){
        .backgroundColor = CUI_COL_PANEL,
        .cornerRadius = CLAY_CORNER_RADIUS(6),
        .border = { .width = { 1, 1, 1, 1, 0 }, .color = CUI_COL_BORDER },
        .layout = {
            .sizing = {
                .width  = WidthPx > 0.0f ? CLAY_SIZING_FIXED(WidthPx) : CLAY_SIZING_GROW(0),
                .height = CLAY_SIZING_FIT(0, 0)
            },
            .padding = CLAY_PADDING_ALL(12),
            .childGap = 8,
            .layoutDirection = CLAY_TOP_TO_BOTTOM
        }
    });

    if (Title.length > 0 && Title.chars) {
        Clay_ElementId TitleId = Clay__HashStringWithOffset(CLAY_STRING("Title"), 0, Id.id);
        Clay_ElementId RuleId  = Clay__HashStringWithOffset(CLAY_STRING("Rule"),  0, Id.id);
        CLAY(TitleId, { .layout = { .sizing = { .width = CLAY_SIZING_GROW(0) } } }) {
            CLAY_TEXT(Title, CLAY_TEXT_CONFIG({
                .fontId = CUI_FONT_ID,
                .fontSize = 19,
                .textColor = CUI_COL_TEXT
            }));
        }
        CLAY(RuleId, {
            .layout = { .sizing = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_FIXED(1) } },
            .backgroundColor = CUI_COL_BORDER
        }) {}
    }

    return true;
}

static inline void cui__card_end(void) {
    Clay__CloseElement();
}

// Titled, bordered panel block (pass CLAY_STRING("") for an untitled card)
#define CUI_CARD(Id, Title, WidthPx) \
    for (int cui__once = cui__card_begin((Id), (Title), (WidthPx)); \
         cui__once; \
         cui__once = 0, cui__card_end())







// Horizontal tab strip with active underline
static inline bool cui_tabs(Clay_ElementId StripId, const Clay_String *Labels, int Count, int *Selected) {
    if (!Labels || Count <= 0 || !Selected) return false;

    bool Changed = false;
    CLAY(StripId, {
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0) },
            .layoutDirection = CLAY_LEFT_TO_RIGHT,
            .childGap = 4
        },
        .border = { .width = { .bottom = 1 }, .color = CUI_COL_BORDER }
    }) {
        for (int i = 0; i < Count; i++) {
            Clay_ElementId TabId = Clay__HashStringWithOffset(CLAY_STRING("Tab"), (uint32_t)i, StripId.id);
            bool IsSel = (*Selected == i);
            bool Over = Clay_PointerOver(TabId);
            if (Over) G_Cui.AnyHovered = true;

            if (Over && G_Cui.MouseDown && G_Cui.ActiveId == 0) G_Cui.ActiveId = TabId.id;
            if (Over && G_Cui.ActiveId == TabId.id && G_Cui.MouseReleased) {
                if (*Selected != i) {
                    *Selected = i;
                    Changed = true;
                }
            }

            Clay_Color Bg = IsSel ? CUI_COL_BTN_IDLE
                          : Over  ? CUI_COL_BTN_HOVER
                                  : (Clay_Color){ 0, 0, 0, 0 };

            CLAY(TabId, {
                .backgroundColor = Bg,
                .layout = { .padding = { .left = 10, .right = 10, .top = 5, .bottom = 5 } },
                .border = { .width = { .bottom = IsSel ? 2 : 0 }, .color = CUI_COL_BTN_ACTIVE }
            }) {
                CLAY_TEXT(Labels[i], CLAY_TEXT_CONFIG({
                    .fontId = CUI_FONT_ID,
                    .fontSize = 17,
                    .textColor = IsSel ? CUI_COL_TEXT : CUI_COL_TEXT_MUTED
                }));
            }
        }
    }
    return Changed;
}




// Dropdown selector with optional caption label (pass CLAY_STRING("") for none).
// Tracks open/closed state automatically via G_Cui.OpenComboId, closes on outside click,
// and returns true on the frame *Selected changes.
static inline bool cui_combo(
    Clay_ElementId Id,
    Clay_String Label,
    const Clay_String *Items,
    int Count,
    int *Selected
) {
    if (!Items || Count <= 0 || !Selected) return false;

    int Before = *Selected;
    bool IsOpen = (G_Cui.OpenComboId == Id.id);

    Clay_ElementId TriggerId  = Clay__HashStringWithOffset(CLAY_STRING("Trigger"),  0, Id.id);
    Clay_ElementId DropdownId = Clay__HashStringWithOffset(CLAY_STRING("Dropdown"), 0, Id.id);

    bool TriggerOver  = Clay_PointerOver(TriggerId);
    bool DropdownOver = IsOpen && Clay_PointerOver(DropdownId);
    if (TriggerOver || DropdownOver) G_Cui.AnyHovered = true;

    // Toggle open/close on trigger press-and-release
    if (TriggerOver && G_Cui.MouseDown && G_Cui.ActiveId == 0) {
        G_Cui.ActiveId = TriggerId.id;
    }
    if (TriggerOver && G_Cui.ActiveId == TriggerId.id && G_Cui.MouseReleased) {
        G_Cui.OpenComboId = IsOpen ? 0 : Id.id;
        IsOpen = !IsOpen;
    }

    // Close if user clicks anywhere outside trigger and dropdown
    if (IsOpen && !TriggerOver && !DropdownOver && G_Cui.MouseReleased) {
        G_Cui.OpenComboId = 0;
        IsOpen = false;
    }

    // Measure trigger width so dropdown matches at least the trigger width
    Clay_ElementData TriggerBox = Clay_GetElementData(TriggerId);
    float MinListW = (TriggerBox.found && TriggerBox.boundingBox.width > 0.0f)
                   ? TriggerBox.boundingBox.width
                   : 140.0f;

    Clay_String DisplayText = (*Selected >= 0 && *Selected < Count)
                            ? Items[*Selected]
                            : CLAY_STRING("Select...");

    const float R = 4.0f;
    Clay_CornerRadius TriggerRadius  = IsOpen ? (Clay_CornerRadius){ R, R, 0.0f, 0.0f } : CLAY_CORNER_RADIUS(R);
    Clay_CornerRadius DropdownRadius = (Clay_CornerRadius){ 0.0f, 0.0f, R, R };

    Clay_Color TriggerBg = IsOpen      ? CUI_COL_BTN_HOVER
                         : TriggerOver ? CUI_COL_BTN_HOVER
                                       : CUI_COL_BTN_IDLE;

    CLAY(Id, {
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_FIT(0, 0) },
            .childGap = 4,
            .layoutDirection = CLAY_TOP_TO_BOTTOM
        }
    }) {
        if (Label.length > 0 && Label.chars) {
            CLAY_TEXT(Label, CLAY_TEXT_CONFIG({
                .fontId = CUI_FONT_ID,
                .fontSize = 14,
                .textColor = CUI_COL_TEXT_MUTED
            }));
        }

        // Trigger field
        CLAY(TriggerId, {
            .layout = {
                .sizing = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_FIT(30, 0) },
                .padding = { .left = 10, .right = 10, .top = 5, .bottom = 5 },
                .childGap = 8,
                .childAlignment = { .y = CLAY_ALIGN_Y_CENTER },
                .layoutDirection = CLAY_LEFT_TO_RIGHT
            },
            .backgroundColor = TriggerBg,
            .cornerRadius = TriggerRadius,
            .border = {
                .width = { 1, 1, 1, 1, 0 },
                .color = IsOpen ? CUI_COL_BTN_ACTIVE : CUI_COL_BORDER
            }
        }) {
            Clay_ElementId ValBoxId = Clay__HashStringWithOffset(CLAY_STRING("ValBox"), 0, Id.id);
            CLAY(ValBoxId, { .layout = { .sizing = { .width = CLAY_SIZING_GROW(0) } } }) {
                CLAY_TEXT(DisplayText, CLAY_TEXT_CONFIG({
                    .fontId = CUI_FONT_ID,
                    .fontSize = 16,
                    .textColor = CUI_COL_TEXT
                }));
            }
            CLAY_TEXT(IsOpen ? CLAY_STRING("^") : CLAY_STRING("v"), CLAY_TEXT_CONFIG({
                .fontId = CUI_FONT_ID,
                .fontSize = 14,
                .textColor = CUI_COL_TEXT_MUTED
            }));
        }

        // Floating dropdown menu joined seamlessly under TriggerId
        if (IsOpen) {
            Clay_Color DropBg = CUI_COL_PANEL;
            DropBg.a = 248;
            CLAY(DropdownId, {
                .backgroundColor = DropBg,
                .cornerRadius = DropdownRadius,
                .border = {
                    .width = { .left = 1, .right = 1, .top = 0, .bottom = 1 },
                    .color = CUI_COL_BTN_ACTIVE
                },
                .layout = {
                    .sizing = {
                        .width  = CLAY_SIZING_FIT(MinListW, 0),
                        .height = CLAY_SIZING_FIT(0, 220)
                    },
                    .padding = CLAY_PADDING_ALL(3),
                    .childGap = 2,
                    .layoutDirection = CLAY_TOP_TO_BOTTOM
                },
                .clip = { .vertical = true, .childOffset = Clay_GetScrollOffset() },
                .floating = {
                    .attachTo = CLAY_ATTACH_TO_ELEMENT_WITH_ID,
                    .parentId = TriggerId.id,
                    .attachPoints = {
                        .element = CLAY_ATTACH_POINT_LEFT_TOP,
                        .parent  = CLAY_ATTACH_POINT_LEFT_BOTTOM
                    },
                    .zIndex = 85
                }
            }) {
                for (int i = 0; i < Count; i++) {
                    Clay_ElementId ItemId = Clay__HashStringWithOffset(CLAY_STRING("Item"), (uint32_t)i, Id.id);
                    bool IsSel = (*Selected == i);
                    bool Over  = Clay_PointerOver(ItemId);
                    if (Over) G_Cui.AnyHovered = true;
                    if (Over && G_Cui.MouseDown && G_Cui.ActiveId == 0) G_Cui.ActiveId = ItemId.id;
                    if (Over && G_Cui.ActiveId == ItemId.id && G_Cui.MouseReleased) {
                        *Selected = i;
                        G_Cui.OpenComboId = 0;
                    }

                    Clay_Color ItemBg = IsSel ? CUI_COL_BTN_ACTIVE
                                      : Over  ? CUI_COL_BTN_HOVER
                                              : (Clay_Color){ 0, 0, 0, 0 };

                    CLAY(ItemId, {
                        .backgroundColor = ItemBg,
                        .cornerRadius = CLAY_CORNER_RADIUS(3),
                        .layout = {
                            .sizing = { .width = CLAY_SIZING_GROW(0) },
                            .padding = { .left = 8, .right = 8, .top = 5, .bottom = 5 }
                        }
                    }) {
                        CLAY_TEXT(Items[i], CLAY_TEXT_CONFIG({
                            .fontId = CUI_FONT_ID,
                            .fontSize = 16,
                            .textColor = CUI_COL_TEXT
                        }));
                    }
                }
            }
        }
    }

    return *Selected != Before;
}







// ============================================================================
// CONTEXT MENU
// ----------------------------------------------------------------------------
// Usage:
//   // 1. Open on right-click (e.g., in your event handler):
//   cui_open_context(event->button.x, event->button.y);
//
//   // 2. Render at the root level of your layout:
//   CUI_CONTEXT_MENU(CLAY_ID("WorldCtx"), &G_Cui.CtxOpen, G_Cui.CtxX, G_Cui.CtxY) {
//       if (cui_menu_item(CLAY_ID("CtxMove"), CLAY_STRING("Move Here"))) {
//           G_Cui.CtxOpen = false;
//       }
//       if (cui_menu_item(CLAY_ID("CtxInspect"), CLAY_STRING("Inspect"))) {
//           G_Cui.CtxOpen = false;
//       }
//   }
// ============================================================================

static inline void cui_open_context(float ScreenX, float ScreenY) {
    G_Cui.CtxOpen = true;
    G_Cui.CtxX = ScreenX;
    G_Cui.CtxY = ScreenY;
}

static inline bool cui__context_menu_begin(Clay_ElementId Id, bool *Open, float X, float Y) {
    if (!Open || !*Open) return false;

    bool OverMenu = Clay_PointerOver(Id);
    if (OverMenu) G_Cui.AnyHovered = true;

    // Close automatically when clicking outside the menu
    if (!OverMenu && G_Cui.MouseReleased) {
        *Open = false;
        return false;
    }

    Clay__OpenElementWithId(Id);
    Clay__ConfigureOpenElement((Clay_ElementDeclaration){
        .backgroundColor = CUI_COL_POPUP, 
        .cornerRadius = CLAY_CORNER_RADIUS(5),
        .border = { .width = { 1, 1, 1, 1, 0 }, .color = CUI_COL_BORDER },
        .layout = {
            .sizing = { .width = CLAY_SIZING_FIT(150, 260), .height = CLAY_SIZING_FIT(0, 0) },
            .padding = CLAY_PADDING_ALL(4),
            .childGap = 2,
            .layoutDirection = CLAY_TOP_TO_BOTTOM
        },
        .floating = {
            .attachTo = CLAY_ATTACH_TO_ROOT,
            .attachPoints = { .element = CLAY_ATTACH_POINT_LEFT_TOP, .parent = CLAY_ATTACH_POINT_LEFT_TOP },
            .offset = { X, Y },
            .zIndex = 90
        }
    });

    return true;
}

static inline void cui__context_menu_end(void) {
    Clay__CloseElement();
}

#define CUI_CONTEXT_MENU(Id, OpenPtr, X, Y) \
    for (int cui__once = cui__context_menu_begin((Id), (OpenPtr), (X), (Y)); \
         cui__once; \
         cui__once = 0, cui__context_menu_end())


// Row item inside CUI_CONTEXT_MENU (returns true when clicked)
static inline bool cui_menu_item(Clay_ElementId Id, Clay_String Label) {
    bool Over = Clay_PointerOver(Id);
    if (Over) G_Cui.AnyHovered = true;
    if (Over && G_Cui.MouseDown && G_Cui.ActiveId == 0) G_Cui.ActiveId = Id.id;
    bool Clicked = Over && G_Cui.ActiveId == Id.id && G_Cui.MouseReleased;

    Clay_Color Bg = (Over && G_Cui.ActiveId == Id.id) ? CUI_COL_BTN_ACTIVE
                  : Over                              ? CUI_COL_BTN_HOVER
                                                      : (Clay_Color){ 0, 0, 0, 0 };

    CLAY(Id, {
        .backgroundColor = Bg,
        .cornerRadius = CLAY_CORNER_RADIUS(3),
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0) },
            .padding = { .left = 10, .right = 10, .top = 5, .bottom = 5 }
        }
    }) {
        CLAY_TEXT(Label, CLAY_TEXT_CONFIG({
            .fontId = CUI_FONT_ID,
            .fontSize = 17,
            .textColor = CUI_COL_TEXT
        }));
    }
    return Clicked;
}






// ============================================================================
// DATA TABLE
// ============================================================================

#define CUI_TABLE_MAX_COLS 8

typedef struct cui_column {
    Clay_String Title;
    Clay_SizingAxis Width;
} cui_column;

static struct {
    cui_column Cols[CUI_TABLE_MAX_COLS];
    int ColCount;
} G_CuiTable;

static inline void cui_table_begin(Clay_ElementId Id, const cui_column *Cols, int ColCount) {
    if (!Cols || ColCount <= 0) {
        G_CuiTable.ColCount = 0;
    } else {
        G_CuiTable.ColCount = ColCount > CUI_TABLE_MAX_COLS ? CUI_TABLE_MAX_COLS : ColCount;
        for (int i = 0; i < G_CuiTable.ColCount; i++) {
            G_CuiTable.Cols[i] = Cols[i];
        }
    }

    Clay__OpenElementWithId(Id);
    Clay__ConfigureOpenElement((Clay_ElementDeclaration){
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0) },
            .layoutDirection = CLAY_TOP_TO_BOTTOM
        },
        .backgroundColor = CUI_COL_PANEL,
        .cornerRadius = CLAY_CORNER_RADIUS(4),
        .border = { .width = { 1, 1, 1, 1, 0 }, .color = CUI_COL_BORDER }
    });

    // Header
    Clay_ElementId HeaderId = Clay__HashStringWithOffset(CLAY_STRING("Header"), 0, Id.id);
    CLAY(HeaderId, {
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0) },
            .layoutDirection = CLAY_LEFT_TO_RIGHT
        },
        .backgroundColor = CUI_COL_BTN_IDLE,
        .border = { .width = { .bottom = 1 }, .color = CUI_COL_BORDER }
    }) {
        for (int i = 0; i < G_CuiTable.ColCount; i++) {
            Clay_ElementId HCellId = Clay__HashStringWithOffset(CLAY_STRING("HCell"), (uint32_t)i, Id.id);
            CLAY(HCellId, {
                .layout = {
                    .sizing = { .width = G_CuiTable.Cols[i].Width },
                    .padding = CLAY_PADDING_ALL(6)
                }
            }) {
                CLAY_TEXT(G_CuiTable.Cols[i].Title, CLAY_TEXT_CONFIG({
                    .fontId = CUI_FONT_ID,
                    .fontSize = 15,
                    .textColor = CUI_COL_TEXT_MUTED
                }));
            }
        }
    }
}

static inline bool cui_table_row(Clay_ElementId RowId, const Clay_String *Cells, int RowIdx, bool Selected) {
    bool Over = Clay_PointerOver(RowId);
    if (Over) G_Cui.AnyHovered = true;
    if (Over && G_Cui.MouseDown && G_Cui.ActiveId == 0) G_Cui.ActiveId = RowId.id;
    bool Clicked = Over && G_Cui.ActiveId == RowId.id && G_Cui.MouseReleased;

    Clay_Color Bg = Selected     ? CUI_COL_BTN_ACTIVE
                  : Over         ? CUI_COL_BTN_HOVER
                  : (RowIdx & 1) ? cui_alpha(CUI_COL_BTN_IDLE, 90.0f)
                                 : (Clay_Color){ 0, 0, 0, 0 };

    CLAY(RowId, {
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0) },
            .layoutDirection = CLAY_LEFT_TO_RIGHT
        },
        .backgroundColor = Bg
    }) {
        for (int i = 0; i < G_CuiTable.ColCount; i++) {
            Clay_ElementId CellId = Clay__HashStringWithOffset(CLAY_STRING("Cell"), (uint32_t)i, RowId.id);
            CLAY(CellId, {
                .layout = {
                    .sizing = { .width = G_CuiTable.Cols[i].Width },
                    .padding = CLAY_PADDING_ALL(6)
                }
            }) {
                CLAY_TEXT(Cells[i], CLAY_TEXT_CONFIG({
                    .fontId = CUI_FONT_ID,
                    .fontSize = 16,
                    .textColor = CUI_COL_TEXT
                }));
            }
        }
    }
    return Clicked;
}

static inline void cui_table_end(void) {
    Clay__CloseElement();
}






// ============================================================================
// COLLAPSIBLE SECTION
// ----------------------------------------------------------------------------
// Usage (scoped block - recommended):
//   static bool SectionOpen = true;
//   CUI_COLLAPSIBLE(CLAY_ID("StatsSec"), CLAY_STRING("Character Stats"), &SectionOpen) {
//       cui_text(CLAY_STRING("Strength: 14"));
//   }
//
// Usage (explicit begin/end):
//   if (cui_collapsible_begin(CLAY_ID("StatsSec"), CLAY_STRING("Character Stats"), &SectionOpen)) {
//       cui_text(CLAY_STRING("Strength: 14"));
//       cui_collapsible_end();
//   }
// ============================================================================

static inline bool cui_collapsible_begin(Clay_ElementId Id, Clay_String Title, bool *Open) {
    if (!Open) return false;

    bool Over = Clay_PointerOver(Id);
    if (Over) G_Cui.AnyHovered = true;
    if (Over && G_Cui.MouseDown && G_Cui.ActiveId == 0) G_Cui.ActiveId = Id.id;
    if (Over && G_Cui.ActiveId == Id.id && G_Cui.MouseReleased) {
        *Open = !(*Open);
    }

    bool Active = (G_Cui.ActiveId == Id.id);
    Clay_Color Bg = Active ? CUI_COL_BTN_ACTIVE
                  : Over   ? CUI_COL_BTN_HOVER
                           : CUI_COL_BTN_IDLE;

    Clay_String Twisty = *Open ? CLAY_STRING("v") : CLAY_STRING(">");
    Clay_ElementId TwistyId = Clay__HashStringWithOffset(CLAY_STRING("Twisty"), 0, Id.id);

    CLAY(Id, {
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0) },
            .padding = { .left = 8, .right = 8, .top = 5, .bottom = 5 },
            .childGap = 6,
            .childAlignment = { .y = CLAY_ALIGN_Y_CENTER },
            .layoutDirection = CLAY_LEFT_TO_RIGHT
        },
        .backgroundColor = Bg,
        .cornerRadius = CLAY_CORNER_RADIUS(4),
        .border = { .width = { 1, 1, 1, 1, 0 }, .color = CUI_COL_BORDER }
    }) {
        CLAY(TwistyId, {
            .layout = {
                .sizing = { .width = CLAY_SIZING_FIXED(14) },
                .childAlignment = { .x = CLAY_ALIGN_X_CENTER }
            }
        }) {
            CLAY_TEXT(Twisty, CLAY_TEXT_CONFIG({
                .fontId = CUI_FONT_ID,
                .fontSize = 16,
                .textColor = CUI_COL_TEXT_MUTED
            }));
        }
        CLAY_TEXT(Title, CLAY_TEXT_CONFIG({
            .fontId = CUI_FONT_ID,
            .fontSize = 17,
            .textColor = CUI_COL_TEXT
        }));
    }

    if (!*Open) return false;

    Clay__OpenElementWithId(Clay__HashStringWithOffset(CLAY_STRING("Body"), 0, Id.id));
    Clay__ConfigureOpenElement((Clay_ElementDeclaration){
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0) },
            .padding = { .left = 14, .top = 6, .bottom = 4 },
            .childGap = 6,
            .layoutDirection = CLAY_TOP_TO_BOTTOM
        }
    });
    return true;
}

static inline void cui_collapsible_end(void) {
    Clay__CloseElement();
}

#define CUI_COLLAPSIBLE(Id, Title, OpenPtr) \
    for (int cui__once = cui_collapsible_begin((Id), (Title), (OpenPtr)); \
         cui__once; \
         cui__once = 0, cui_collapsible_end())





// ============================================================================
// CHECKBOX
// ============================================================================

static inline bool cui_checkbox(Clay_ElementId Id, Clay_String Label, bool *Value) {
    if (!Value) return false;

    bool Over = Clay_PointerOver(Id);
    if (Over) G_Cui.AnyHovered = true;
    if (Over && G_Cui.MouseDown && G_Cui.ActiveId == 0) G_Cui.ActiveId = Id.id;
    bool Clicked = Over && G_Cui.ActiveId == Id.id && G_Cui.MouseReleased;
    if (Clicked) *Value = !(*Value);

    Clay_Color BoxBg = *Value ? CUI_COL_BTN_ACTIVE
                     : Over   ? CUI_COL_BTN_HOVER
                              : CUI_COL_PANEL;

    Clay_ElementId BoxId = Clay__HashStringWithOffset(CLAY_STRING("Box"), 0, Id.id);

    CLAY(Id, {
        .layout = {
            .layoutDirection = CLAY_LEFT_TO_RIGHT,
            .childGap = 8,
            .childAlignment = { .y = CLAY_ALIGN_Y_CENTER }
        }
    }) {
        CLAY(BoxId, {
            .layout = {
                .sizing = { .width = CLAY_SIZING_FIXED(18), .height = CLAY_SIZING_FIXED(18) },
                .childAlignment = { .x = CLAY_ALIGN_X_CENTER, .y = CLAY_ALIGN_Y_CENTER }
            },
            .backgroundColor = BoxBg,
            .cornerRadius = CLAY_CORNER_RADIUS(3),
            .border = { .width = { 1, 1, 1, 1, 0 }, .color = Over ? CUI_COL_TEXT : CUI_COL_BORDER }
        }) {
            if (*Value) {
                CLAY_TEXT(CLAY_STRING("X"), CLAY_TEXT_CONFIG({
                    .fontId = CUI_FONT_ID,
                    .fontSize = 14,
                    .textColor = CUI_COL_TEXT
                }));
            }
        }
        CLAY_TEXT(Label, CLAY_TEXT_CONFIG({
            .fontId = CUI_FONT_ID,
            .fontSize = 17,
            .textColor = CUI_COL_TEXT
        }));
    }
    return Clicked;
}



// Single radio option button, returns true on the frame it is clicked
static inline bool cui_radio(Clay_ElementId Id, Clay_String Label, bool Selected) {
    bool Over = Clay_PointerOver(Id);
    if (Over) G_Cui.AnyHovered = true;
    if (Over && G_Cui.MouseDown && G_Cui.ActiveId == 0) G_Cui.ActiveId = Id.id;
    bool Clicked = Over && G_Cui.ActiveId == Id.id && G_Cui.MouseReleased;

    Clay_Color OuterBg = Selected ? CUI_COL_BTN_ACTIVE
                       : Over     ? CUI_COL_BTN_HOVER
                                  : CUI_COL_PANEL;

    Clay_ElementId CircleId = Clay__HashStringWithOffset(CLAY_STRING("Circle"), 0, Id.id);
    Clay_ElementId DotId    = Clay__HashStringWithOffset(CLAY_STRING("Dot"),    0, Id.id);

    CLAY(Id, {
        .layout = {
            .layoutDirection = CLAY_LEFT_TO_RIGHT,
            .childGap = 8,
            .childAlignment = { .y = CLAY_ALIGN_Y_CENTER }
        }
    }) {
        CLAY(CircleId, {
            .layout = {
                .sizing = { .width = CLAY_SIZING_FIXED(18), .height = CLAY_SIZING_FIXED(18) },
                .childAlignment = { .x = CLAY_ALIGN_X_CENTER, .y = CLAY_ALIGN_Y_CENTER }
            },
            .backgroundColor = OuterBg,
            .cornerRadius = CLAY_CORNER_RADIUS(9.0f),
            .border = { .width = { 1, 1, 1, 1, 0 }, .color = Over ? CUI_COL_TEXT : CUI_COL_BORDER }
        }) {
            if (Selected) {
                CLAY(DotId, {
                    .layout = { .sizing = { .width = CLAY_SIZING_FIXED(8), .height = CLAY_SIZING_FIXED(8) } },
                    .backgroundColor = CUI_COL_TEXT,
                    .cornerRadius = CLAY_CORNER_RADIUS(4.0f)
                }) {}
            }
        }
        if (Label.length > 0 && Label.chars) {
            CLAY_TEXT(Label, CLAY_TEXT_CONFIG({
                .fontId = CUI_FONT_ID,
                .fontSize = 17,
                .textColor = CUI_COL_TEXT
            }));
        }
    }
    return Clicked;
}




// Pill on/off toggle switch with optional label (pass CLAY_STRING("") for label-less).
// Toggles *Value on click-release and returns true on the frame it changes.
static inline bool cui_toggle(Clay_ElementId Id, Clay_String Label, bool *Value) {
    if (!Value) return false;

    bool Over = Clay_PointerOver(Id);
    if (Over) G_Cui.AnyHovered = true;
    if (Over && G_Cui.MouseDown && G_Cui.ActiveId == 0) G_Cui.ActiveId = Id.id;
    bool Clicked = Over && G_Cui.ActiveId == Id.id && G_Cui.MouseReleased;
    if (Clicked) *Value = !(*Value);

    const float TrackW   = 38.0f;
    const float TrackH   = 20.0f;
    const float TrackPad = 2.0f;
    const float KnobSize = TrackH - (2.0f * TrackPad); // 16px
    uint16_t LeftPad     = *Value ? (uint16_t)(TrackW - TrackPad - KnobSize) : (uint16_t)TrackPad;

    Clay_Color TrackBg = *Value ? CUI_COL_BTN_ACTIVE
                       : Over   ? CUI_COL_BTN_HOVER
                                : CUI_COL_PANEL;

    Clay_ElementId TrackId = Clay__HashStringWithOffset(CLAY_STRING("Track"), 0, Id.id);
    Clay_ElementId KnobId  = Clay__HashStringWithOffset(CLAY_STRING("Knob"),  0, Id.id);

    CLAY(Id, {
        .layout = {
            .sizing = { .width = CLAY_SIZING_FIT(0, 0), .height = CLAY_SIZING_FIT(0, 0) },
            .childGap = 8,
            .childAlignment = { .y = CLAY_ALIGN_Y_CENTER },
            .layoutDirection = CLAY_LEFT_TO_RIGHT
        }
    }) {
        CLAY(TrackId, {
            .layout = {
                .sizing = { .width = CLAY_SIZING_FIXED(TrackW), .height = CLAY_SIZING_FIXED(TrackH) },
                .padding = { .left = LeftPad, .right = (uint16_t)TrackPad, .top = (uint16_t)TrackPad, .bottom = (uint16_t)TrackPad },
                .childAlignment = { .x = CLAY_ALIGN_X_LEFT, .y = CLAY_ALIGN_Y_CENTER }
            },
            .backgroundColor = TrackBg,
            .cornerRadius = CLAY_CORNER_RADIUS(TrackH * 0.5f),
            .border = {
                .width = { 1, 1, 1, 1, 0 },
                .color = Over ? CUI_COL_TEXT : CUI_COL_BORDER
            }
        }) {
            CLAY(KnobId, {
                .layout = { .sizing = { .width = CLAY_SIZING_FIXED(KnobSize), .height = CLAY_SIZING_FIXED(KnobSize) } },
                .backgroundColor = CUI_COL_TEXT,
                .cornerRadius = CLAY_CORNER_RADIUS(KnobSize * 0.5f)
            }) {}
        }

        if (Label.length > 0 && Label.chars) {
            CLAY_TEXT(Label, CLAY_TEXT_CONFIG({
                .fontId = CUI_FONT_ID,
                .fontSize = 17,
                .textColor = CUI_COL_TEXT
            }));
        }
    }

    return Clicked;
}





// ============================================================================
// LISTBOX
// ============================================================================

static inline bool cui_listbox(Clay_ElementId Id, const Clay_String *Items, int Count, int *Selected) {
    if (!Items || Count <= 0 || !Selected) return false;
    int Before = *Selected;

    CLAY(Id, {
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0) },
            .padding = CLAY_PADDING_ALL(4),
            .childGap = 2,
            .layoutDirection = CLAY_TOP_TO_BOTTOM
        },
        .backgroundColor = CUI_COL_PANEL,
        .cornerRadius = CLAY_CORNER_RADIUS(4),
        .border = { .width = { 1, 1, 1, 1, 0 }, .color = CUI_COL_BORDER }
    }) {
        for (int i = 0; i < Count; i++) {
            Clay_ElementId RowId = Clay__HashStringWithOffset(CLAY_STRING("Item"), (uint32_t)i, Id.id);
            bool IsSel = (*Selected == i);
            bool Over = Clay_PointerOver(RowId);
            if (Over) G_Cui.AnyHovered = true;
            if (Over && G_Cui.MouseDown && G_Cui.ActiveId == 0) G_Cui.ActiveId = RowId.id;
            if (Over && G_Cui.ActiveId == RowId.id && G_Cui.MouseReleased) *Selected = i;

            Clay_Color Bg = IsSel ? CUI_COL_BTN_ACTIVE
                          : Over  ? CUI_COL_BTN_HOVER
                                  : (Clay_Color){ 0, 0, 0, 0 };

            CLAY(RowId, {
                .layout = {
                    .sizing = { .width = CLAY_SIZING_GROW(0) },
                    .padding = { .left = 8, .right = 8, .top = 5, .bottom = 5 }
                },
                .backgroundColor = Bg,
                .cornerRadius = CLAY_CORNER_RADIUS(3)
            }) {
                CLAY_TEXT(Items[i], CLAY_TEXT_CONFIG({
                    .fontId = CUI_FONT_ID,
                    .fontSize = 16,
                    .textColor = CUI_COL_TEXT
                }));
            }
        }
    }
    return *Selected != Before;
}




/* ============================================================================
 * TEXT INPUT (Single-line)
 * ----------------------------------------------------------------------------
 * Full integration lifecycle (3 steps):
 *
 * 1. Forward SDL3 events in SDL_AppEvent():
 *    if (event->type == SDL_EVENT_TEXT_INPUT) {
 *        const char *txt = event->text.text;
 *        for (int i = 0; txt[i] != '\0' && G_Cui.TextInputLen < (int)sizeof(G_Cui.TextInputBuf) - 1; i++) {
 *            G_Cui.TextInputBuf[G_Cui.TextInputLen++] = txt[i];
 *        }
 *    } else if (event->type == SDL_EVENT_KEY_DOWN) {
 *        switch (event->key.key) {
 *            case SDLK_BACKSPACE: G_Cui.KeyBackspace = true; break;
 *            case SDLK_DELETE:    G_Cui.KeyDelete    = true; break;
 *            case SDLK_LEFT:      G_Cui.KeyLeft      = true; break;
 *            case SDLK_RIGHT:     G_Cui.KeyRight     = true; break;
 *            case SDLK_HOME:      G_Cui.KeyHome      = true; break;
 *            case SDLK_END:       G_Cui.KeyEnd       = true; break;
 *            case SDLK_RETURN:    G_Cui.KeyEnter     = true; break;
 *            case SDLK_ESCAPE:    G_Cui.KeyEscape    = true; break;
 *        }
 *    }
 *
 * 2. Block game hotkeys & toggle SDL text input while typing (in SDL_AppIterate):
 *    bool IsTyping = (G_Cui.FocusedInputId != 0);
 *    if (IsTyping && !SDL_TextInputActive(window))  SDL_StartTextInput(window);
 *    if (!IsTyping && SDL_TextInputActive(window))  SDL_StopTextInput(window);
 *    // In your gameplay key handler: if (G_Cui.FocusedInputId != 0) skip hotkeys!
 *
 * 3. Render the widget in your layout & reset events at the end of the frame:
 *    static char Name[32] = "Jiub";
 *    cui_text_input(CLAY_ID("NameInput"), CLAY_STRING("Enter name..."), Name, sizeof(Name), dt);
 *
 *    // After Clay_EndLayout():
 *    cui_clear_input_events();
 * ============================================================================ */

static inline void cui_clear_input_events(void) {
    G_Cui.TextInputLen = 0;
    G_Cui.KeyBackspace = false;
    G_Cui.KeyDelete    = false;
    G_Cui.KeyLeft      = false;
    G_Cui.KeyRight     = false;
    G_Cui.KeyHome      = false;
    G_Cui.KeyEnd       = false;
    G_Cui.KeyEnter     = false;
    G_Cui.KeyEscape    = false;
}
// Single-line text input over a caller-owned NUL-terminated buffer.
// Returns true whenever Buffer changes this frame.
static inline bool cui_text_input(
    Clay_ElementId Id,
    Clay_String Placeholder,
    char *Buffer,
    int Capacity,
    float Dt
) {
    if (!Buffer || Capacity <= 1) return false;

    int Len = 0;
    while (Len < Capacity - 1 && Buffer[Len] != '\0') Len++;
    Buffer[Len] = '\0';

    bool Over = Clay_PointerOver(Id);
    if (Over) G_Cui.AnyHovered = true;

    // Click inside to focus; click outside to blur
    if (G_Cui.MouseReleased) {
        if (Over) {
            if (G_Cui.FocusedInputId != Id.id) {
                G_Cui.FocusedInputId = Id.id;
                G_Cui.CaretPos = Len;
                G_Cui.CaretBlinkSec = 0.0f;
            }
        } else if (G_Cui.FocusedInputId == Id.id) {
            G_Cui.FocusedInputId = 0;
        }
    }

    bool Focused = (G_Cui.FocusedInputId == Id.id);
    bool Changed = false;

    if (Focused) {
        G_Cui.CaretBlinkSec += Dt;
        if (G_Cui.CaretBlinkSec > 1.0f) G_Cui.CaretBlinkSec -= 1.0f;
        if (G_Cui.CaretPos < 0) G_Cui.CaretPos = 0;
        if (G_Cui.CaretPos > Len) G_Cui.CaretPos = Len;

        // Cursor navigation
        if (G_Cui.KeyLeft && G_Cui.CaretPos > 0) {
            G_Cui.CaretPos--;
            while (G_Cui.CaretPos > 0 && (((unsigned char)Buffer[G_Cui.CaretPos] & 0xC0u) == 0x80u)) {
                G_Cui.CaretPos--;
            }
            G_Cui.CaretBlinkSec = 0.0f;
        }
        if (G_Cui.KeyRight && G_Cui.CaretPos < Len) {
            G_Cui.CaretPos++;
            while (G_Cui.CaretPos < Len && (((unsigned char)Buffer[G_Cui.CaretPos] & 0xC0u) == 0x80u)) {
                G_Cui.CaretPos++;
            }
            G_Cui.CaretBlinkSec = 0.0f;
        }
        if (G_Cui.KeyHome) { G_Cui.CaretPos = 0;   G_Cui.CaretBlinkSec = 0.0f; }
        if (G_Cui.KeyEnd)  { G_Cui.CaretPos = Len; G_Cui.CaretBlinkSec = 0.0f; }

        // Backspace
        if (G_Cui.KeyBackspace && G_Cui.CaretPos > 0) {
            int From = G_Cui.CaretPos - 1;
            while (From > 0 && (((unsigned char)Buffer[From] & 0xC0u) == 0x80u)) From--;
            int DelBytes = G_Cui.CaretPos - From;
            for (int i = From; i <= Len - DelBytes; i++) Buffer[i] = Buffer[i + DelBytes];
            Len -= DelBytes;
            G_Cui.CaretPos = From;
            G_Cui.CaretBlinkSec = 0.0f;
            Changed = true;
        }

        // Delete
        if (G_Cui.KeyDelete && G_Cui.CaretPos < Len) {
            int To = G_Cui.CaretPos + 1;
            while (To < Len && (((unsigned char)Buffer[To] & 0xC0u) == 0x80u)) To++;
            int DelBytes = To - G_Cui.CaretPos;
            for (int i = G_Cui.CaretPos; i <= Len - DelBytes; i++) Buffer[i] = Buffer[i + DelBytes];
            Len -= DelBytes;
            G_Cui.CaretBlinkSec = 0.0f;
            Changed = true;
        }

        // Insert typed UTF-8 characters
        if (G_Cui.TextInputLen > 0) {
            int Space = (Capacity - 1) - Len;
            int Insert = G_Cui.TextInputLen < Space ? G_Cui.TextInputLen : Space;
            if (Insert > 0) {
                for (int i = Len; i >= G_Cui.CaretPos; i--) Buffer[i + Insert] = Buffer[i];
                for (int i = 0; i < Insert; i++) Buffer[G_Cui.CaretPos + i] = G_Cui.TextInputBuf[i];
                Len += Insert;
                G_Cui.CaretPos += Insert;
                G_Cui.CaretBlinkSec = 0.0f;
                Changed = true;
            }
        }

        if (G_Cui.KeyEnter || G_Cui.KeyEscape) {
            G_Cui.FocusedInputId = 0;
            Focused = false;
        }
    }

    // Build visible text (with a '|' caret inserted at CaretPos when focused & visible)
    static char RenderBuf[16][260];
    static uint32_t RenderSlot = 0;
    char *Out = RenderBuf[RenderSlot++ & 15];
    int OutLen = 0;

    bool ShowCaret = Focused && (G_Cui.CaretBlinkSec < 0.5f);
    if (Focused) {
        int LeftLen = G_Cui.CaretPos < 256 ? G_Cui.CaretPos : 256;
        for (int i = 0; i < LeftLen; i++) Out[OutLen++] = Buffer[i];
        Out[OutLen++] = ShowCaret ? '|' : ' ';
        for (int i = G_Cui.CaretPos; i < Len && OutLen < 258; i++) Out[OutLen++] = Buffer[i];
        Out[OutLen] = '\0';
    }

    Clay_String DisplayStr = Focused   ? (Clay_String){ .chars = Out, .length = OutLen }
                           : (Len > 0) ? (Clay_String){ .chars = Buffer, .length = Len }
                                       : Placeholder;

    Clay_Color TextCol = (Focused || Len > 0) ? CUI_COL_TEXT : CUI_COL_TEXT_MUTED;

    CLAY(Id, {
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_FIXED(30) },
            .padding = { .left = 10, .right = 10, .top = 5, .bottom = 5 },
            .childAlignment = { .y = CLAY_ALIGN_Y_CENTER }
        },
        .backgroundColor = CUI_COL_PANEL,
        .cornerRadius = CLAY_CORNER_RADIUS(4),
        .border = {
            .width = { 1, 1, 1, 1, 0 },
            .color = Focused ? CUI_COL_BTN_ACTIVE : (Over ? CUI_COL_TEXT : CUI_COL_BORDER)
        },
        .clip = { .horizontal = true }
    }) {
        if (DisplayStr.length > 0 && DisplayStr.chars) {
            CLAY_TEXT(DisplayStr, CLAY_TEXT_CONFIG({
                .fontId = CUI_FONT_ID,
                .fontSize = 16,
                .textColor = TextCol,
                .wrapMode = CLAY_TEXT_WRAP_NONE
            }));
        }
    }

    return Changed;
}






// ============================================================================
// SCROLL CONTAINER & SCROLLBAR
// ----------------------------------------------------------------------------
// Usage (scoped block - recommended):
//   CUI_SCROLL(CLAY_ID("LogScroll"), 350.0f) {
//       cui_text(CLAY_STRING("Line 1"));
//       cui_text(CLAY_STRING("Line 2"));
//   }
//
// Usage (explicit begin/end):
//   Clay_ElementId ScrollId = CLAY_ID("LogScroll");
//   cui_scroll_begin(ScrollId, 350.0f);
//   cui_text(CLAY_STRING("Line 1"));
//   cui_scroll_end(ScrollId);
// ============================================================================

static inline void cui_scroll_begin(Clay_ElementId Id, float MaxHeightPx) {
    if (Clay_PointerOver(Id)) G_Cui.AnyHovered = true;
    Clay__OpenElementWithId(Id);
    Clay__ConfigureOpenElement((Clay_ElementDeclaration){
        .layout = {
            .sizing = {
                .width  = CLAY_SIZING_GROW(0),
                .height = CLAY_SIZING_FIT(0, MaxHeightPx)
            },
            .layoutDirection = CLAY_TOP_TO_BOTTOM
        },
        .clip = {
            .vertical = true,
            .childOffset = Clay_GetScrollOffset()
        }
    });
}

static inline void cui_scroll_end(Clay_ElementId Id) {
    Clay__CloseElement();

    Clay_ScrollContainerData Data = Clay_GetScrollContainerData(Id);
    if (!Data.found || !Data.scrollPosition) return;
    float ViewH = Data.scrollContainerDimensions.height;
    float ContentH = Data.contentDimensions.height;
    float Scrollable = ContentH - ViewH;
    if (Scrollable <= 1.0f) return;

    Clay_ElementId ThumbId = Clay__HashStringWithOffset(CLAY_STRING("Thumb"), 0, Id.id);
    bool Over = Clay_PointerOver(ThumbId);
    if (Over) G_Cui.AnyHovered = true;
    if (Over && G_Cui.MouseDown && G_Cui.ActiveId == 0) G_Cui.ActiveId = ThumbId.id;
    bool Dragging = (G_Cui.ActiveId == ThumbId.id) && G_Cui.MouseDown;

    float ThumbH = (ViewH / ContentH) * ViewH;
    if (ThumbH < 16.0f) ThumbH = 16.0f;
    float Travel = ViewH - ThumbH;

    if (Dragging && Travel > 0.0f) {
        Clay_ElementData Box = Clay_GetElementData(Id);
        float RelY = G_Cui.MouseY - Box.boundingBox.y - (ThumbH * 0.5f);
        float Pct = RelY / Travel;
        if (Pct < 0.0f) Pct = 0.0f;
        if (Pct > 1.0f) Pct = 1.0f;
        Data.scrollPosition->y = -Pct * Scrollable;
    }

    float Pct = (-Data.scrollPosition->y) / Scrollable;
    if (Pct < 0.0f) Pct = 0.0f;
    if (Pct > 1.0f) Pct = 1.0f;

    CLAY(ThumbId, {
        .layout = {
            .sizing = {
                .width  = CLAY_SIZING_FIXED(6),
                .height = CLAY_SIZING_FIXED(ThumbH)
            }
        },
        .backgroundColor = Dragging ? CUI_COL_BTN_ACTIVE
                         : Over     ? CUI_COL_BTN_HOVER
                                    : CUI_COL_BORDER,
        .cornerRadius = CLAY_CORNER_RADIUS(3),
        .floating = {
            .attachTo = CLAY_ATTACH_TO_ELEMENT_WITH_ID,
            .parentId = Id.id,
            .attachPoints = {
                .element = CLAY_ATTACH_POINT_RIGHT_TOP,
                .parent  = CLAY_ATTACH_POINT_RIGHT_TOP
            },
            .offset = { -2.0f, Pct * Travel },
            .zIndex = 20
        }
    }) {}
}

#define CUI_SCROLL(Id, MaxHeightPx) \
    for (int cui__once = (cui_scroll_begin((Id), (MaxHeightPx)), 1); \
         cui__once; \
         cui__once = 0, cui_scroll_end((Id)))




// ============================================================================
// SPLIT PANE
// ----------------------------------------------------------------------------
// Usage (explicit begin / next / end):
//   static float SplitRatio = 0.65f;
//   if (cui_split_begin(CLAY_ID("MainSplit"), &SplitRatio, false, 200.0f, 200.0f)) {
//       // Pane 1 (left or top)
//       cui_split_next();
//       // Pane 2 (right or bottom)
//       cui_split_end();
//   }
//
// Usage (scoped macro):
//   CUI_SPLIT(CLAY_ID("MainSplit"), &SplitRatio, false, 200.0f, 200.0f) {
//       // Pane 1
//       cui_split_next();
//       // Pane 2
//   }
// ============================================================================

static inline bool cui_split_begin(
    Clay_ElementId Id,
    float *Ratio,
    bool Vertical,
    float MinFirstPx,
    float MinSecondPx
) {
    if (!Ratio || G_Cui.SplitDepth >= CUI_MAX_SPLIT_NESTING) return false;

    G_Cui.Splits[G_Cui.SplitDepth].Id = Id.id;
    G_Cui.Splits[G_Cui.SplitDepth].Vertical = Vertical;
    G_Cui.SplitDepth++;

    Clay_ElementId DividerId = Clay__HashStringWithOffset(CLAY_STRING("SplitDivider"), 0, Id.id);
    Clay_ElementData Box = Clay_GetElementData(Id);
    float Extent = Vertical ? Box.boundingBox.height : Box.boundingBox.width;

    const float DividerSize = 6.0f;
    float Low  = Extent > DividerSize ? MinFirstPx / Extent : 0.05f;
    float High = Extent > DividerSize ? 1.0f - ((MinSecondPx + DividerSize) / Extent) : 0.95f;
    if (Low < 0.0f) Low = 0.0f;
    if (Low > 1.0f) Low = 1.0f;
    if (High < Low) High = Low;
    if (High > 1.0f) High = 1.0f;

    // Guard against NaN / Inf
    if (!(*Ratio == *Ratio) || *Ratio < -1e9f || *Ratio > 1e9f) *Ratio = 0.5f;

    bool Over = Clay_PointerOver(DividerId);
    if (Over) G_Cui.AnyHovered = true;
    if (Over && G_Cui.MouseDown && G_Cui.ActiveId == 0) {
        G_Cui.ActiveId = DividerId.id;
    }

    bool Dragging = (G_Cui.ActiveId == DividerId.id) && G_Cui.MouseDown;
    if (Dragging && Extent > DividerSize) {
        G_Cui.AnyHovered = true;
        float Pos = Vertical ? (G_Cui.MouseY - Box.boundingBox.y)
                             : (G_Cui.MouseX - Box.boundingBox.x);
        *Ratio = (Pos - (DividerSize * 0.5f)) / Extent;
    }

    if (*Ratio < Low)  *Ratio = Low;
    if (*Ratio > High) *Ratio = High;

    // Outer split container
    Clay__OpenElementWithId(Id);
    Clay__ConfigureOpenElement((Clay_ElementDeclaration){
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_GROW(0) },
            .layoutDirection = Vertical ? CLAY_TOP_TO_BOTTOM : CLAY_LEFT_TO_RIGHT
        }
    });

    // First pane
    Clay_ElementId FirstId = Clay__HashStringWithOffset(CLAY_STRING("FirstPane"), 0, Id.id);
    Clay__OpenElementWithId(FirstId);
    Clay__ConfigureOpenElement((Clay_ElementDeclaration){
        .layout = {
            .sizing = {
                .width  = Vertical ? CLAY_SIZING_GROW(0) : CLAY_SIZING_PERCENT(*Ratio),
                .height = Vertical ? CLAY_SIZING_PERCENT(*Ratio) : CLAY_SIZING_GROW(0)
            },
            .layoutDirection = CLAY_TOP_TO_BOTTOM
        },
        .clip = { .horizontal = true, .vertical = true }
    });

    return true;
}

static inline void cui_split_next(void) {
    if (G_Cui.SplitDepth <= 0) return;

    uint32_t ParentId = G_Cui.Splits[G_Cui.SplitDepth - 1].Id;
    bool Vertical     = G_Cui.Splits[G_Cui.SplitDepth - 1].Vertical;

    // Close FirstPane
    Clay__CloseElement();

    // Draw draggable divider bar
    Clay_ElementId DividerId = Clay__HashStringWithOffset(CLAY_STRING("SplitDivider"), 0, ParentId);
    bool Over     = Clay_PointerOver(DividerId);
    bool Dragging = (G_Cui.ActiveId == DividerId.id) && G_Cui.MouseDown;
    Clay_Color DivBg = Dragging ? CUI_COL_BTN_ACTIVE
                     : Over     ? CUI_COL_BTN_HOVER
                                : CUI_COL_BORDER;

    CLAY(DividerId, {
        .layout = {
            .sizing = {
                .width  = Vertical ? CLAY_SIZING_GROW(0) : CLAY_SIZING_FIXED(6),
                .height = Vertical ? CLAY_SIZING_FIXED(6) : CLAY_SIZING_GROW(0)
            }
        },
        .backgroundColor = DivBg
    }) {}

    // Open SecondPane
    Clay_ElementId SecondId = Clay__HashStringWithOffset(CLAY_STRING("SecondPane"), 0, ParentId);
    Clay__OpenElementWithId(SecondId);
    Clay__ConfigureOpenElement((Clay_ElementDeclaration){
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_GROW(0) },
            .layoutDirection = CLAY_TOP_TO_BOTTOM
        },
        .clip = { .horizontal = true, .vertical = true }
    });
}

static inline void cui_split_end(void) {
    if (G_Cui.SplitDepth <= 0) return;
    G_Cui.SplitDepth--;
    Clay__CloseElement(); // Close SecondPane
    Clay__CloseElement(); // Close outer split container
}

#define CUI_SPLIT(Id, RatioPtr, Vertical, MinFirstPx, MinSecondPx) \
    for (int cui__once = cui_split_begin((Id), (RatioPtr), (Vertical), (MinFirstPx), (MinSecondPx)); \
         cui__once; \
         cui__once = 0, cui_split_end())

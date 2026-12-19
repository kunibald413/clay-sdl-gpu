#pragma once

#include "cui.h"

typedef struct cui_showcase_page {
    Clay_String Title;
    void (*Draw)(float Dt);
} cui_showcase_page;

// ============================================================================
// SHOWCASE PAGES (add new pages here one by one)
// ============================================================================

static inline cui_theme cui_showcase_green_theme(void) {
    return (cui_theme){
        .Panel     = (Clay_Color){  20,  32,  26, 230 },
        .BtnIdle   = (Clay_Color){  34,  56,  45, 240 },
        .BtnHover  = (Clay_Color){  50,  82,  66, 245 },
        .BtnActive = (Clay_Color){  78, 156, 108, 255 },
        .BtnDis    = (Clay_Color){  24,  34,  29, 210 },
        .Border    = (Clay_Color){  74, 118,  92, 255 },
        .Text      = (Clay_Color){ 228, 244, 234, 255 },
        .TextMuted = (Clay_Color){ 126, 156, 138, 255 }
    };
}

static inline void cui_showcase_basics(float Dt) {
    (void)Dt;
    static int Clicks = 0;
    static int ActiveTheme = 0; // 0 = Default Warm, 1 = Forest Green

    // Buttons & Tooltip
    CLAY(CLAY_ID("BtnRow"), { .layout = { .layoutDirection = CLAY_LEFT_TO_RIGHT, .childGap = 8 } }) {
        if (cui_button(CLAY_ID("DemoBtn"), CLAY_STRING("Click Me"), false)) {
            Clicks++;
            cui_toast(CUI_COL_BTN_ACTIVE, 2.0f, "Clicked %d times", Clicks);
        }
        cui_button(CLAY_ID("DemoBtnDis"), CLAY_STRING("Disabled"), true);
    }
    cui_tooltip(CLAY_ID("DemoBtn"), CLAY_STRING("Hover tooltip example"));

    // Badges
    CLAY(CLAY_ID("BadgeRow"), { .layout = { .layoutDirection = CLAY_LEFT_TO_RIGHT, .childGap = 8 } }) {
        cui_badge(CLAY_ID("Bdg1"), CLAY_STRING("Idle"), CUI_COL_BTN_IDLE, CUI_COL_BORDER);
        cui_badge(CLAY_ID("Bdg2"), CLAY_STRING("Active"), CUI_COL_BTN_ACTIVE, CUI_COL_BORDER);
    }

    cui_separator();

    // Persistent Theme Switcher
    cui_text(CLAY_STRING("Theme (persists across all pages):"));
    CLAY(CLAY_ID("ThemeBtnRow"), { .layout = { .layoutDirection = CLAY_LEFT_TO_RIGHT, .childGap = 8 } }) {
        if (cui_button(CLAY_ID("ThemeWarmBtn"), CLAY_STRING("Default Warm"), ActiveTheme == 0)) {
            ActiveTheme = 0;
            cui_set_theme(cui_default_theme());
            cui_toast(CUI_COL_BTN_ACTIVE, 2.0f, "Applied Default Warm theme");
        }
        if (cui_button(CLAY_ID("ThemeGreenBtn"), CLAY_STRING("Forest Green"), ActiveTheme == 1)) {
            ActiveTheme = 1;
            cui_set_theme(cui_showcase_green_theme());
            cui_toast(CUI_COL_BTN_ACTIVE, 2.0f, "Applied Forest Green theme");
        }
    }

    cui_nav_item(CLAY_ID("ThemePreviewNav"), CLAY_STRING("Sidebar Navigation Item"), CLAY_STRING("Tag"), true);
}






static inline void cui_showcase_segmented(float Dt) {
    (void)Dt;
    static int QualityIdx = 1;
    static const Clay_String QualityLabels[] = {
        CLAY_STRING_CONST("Low"),
        CLAY_STRING_CONST("Medium"),
        CLAY_STRING_CONST("High"),
        CLAY_STRING_CONST("Ultra")
    };

    cui_text(CLAY_STRING("Graphics Quality (1-of-4 radio strip):"));
    if (cui_segmented(CLAY_ID("DemoSegQuality"), QualityLabels, 4, &QualityIdx)) {
        cui_toast(CUI_COL_BTN_ACTIVE, 1.5f, "Quality set to %.*s",
            QualityLabels[QualityIdx].length, QualityLabels[QualityIdx].chars);
    }

    cui_separator();

    static int SpeedIdx = 0;
    static const Clay_String SpeedLabels[] = {
        CLAY_STRING_CONST("1x"),
        CLAY_STRING_CONST("2x"),
        CLAY_STRING_CONST("4x")
    };

    cui_text(CLAY_STRING("Playback Speed (1-of-3 radio strip):"));
    cui_segmented(CLAY_ID("DemoSegSpeed"), SpeedLabels, 3, &SpeedIdx);
}







static inline void cui_showcase_sliders(float Dt) {
    (void)Dt;
    static float ContinuousVal = 0.65f;
    static float SteppedVal = 40.0f;

    cui_text(CLAY_STRING("Continuous Slider (0.00 -> 1.00):"));
    cui_slider(CLAY_ID("DemoSliderCont"), &ContinuousVal, 0.0f, 1.0f, 0.0f, true);

    cui_text(CLAY_STRING("Stepped Slider (0 -> 100, step 10):"));
    cui_slider(CLAY_ID("DemoSliderStep"), &SteppedVal, 0.0f, 100.0f, 10.0f, true);

    cui_separator();

    cui_text(CLAY_STRING("Fixed-Width Progress Bar (driven by top slider):"));
    cui_progress(CLAY_ID("DemoProgFixed"), ContinuousVal, 240.0f, CUI_COL_BTN_ACTIVE);

    cui_text(CLAY_STRING("Full-Width Grow Progress Bar (driven by bottom slider):"));
    cui_progress_grow(CLAY_ID("DemoProgGrow"), SteppedVal / 100.0f, 18.0f, (Clay_Color){ 88, 156, 98, 255 });
}

static inline void cui_showcase_toggles(float Dt) {
    (void)Dt;
    static int32_t Qty = 5;
    static bool ChkA = true, ChkB = false;
    static bool TogA = true, TogB = false;

    cui_text(CLAY_STRING("Integer Stepper (0 to 20):"));
    cui_stepper(CLAY_ID("DemoStepper"), &Qty, 0, 20, 1, false);

    cui_separator();

    cui_checkbox(CLAY_ID("DemoChk1"), CLAY_STRING("Enable V-Sync"), &ChkA);
    cui_checkbox(CLAY_ID("DemoChk2"), CLAY_STRING("Show FPS Counter"), &ChkB);

    cui_separator();

    cui_toggle(CLAY_ID("DemoTog1"), CLAY_STRING("Auto-Save"), &TogA);
    cui_toggle(CLAY_ID("DemoTog2"), CLAY_STRING("Compact Layout"), &TogB);

    cui_separator();
    static int RadioChoice = 0;
    if (cui_radio(CLAY_ID("DemoRad0"), CLAY_STRING("Alice"),   RadioChoice == 0)) RadioChoice = 0;
    if (cui_radio(CLAY_ID("DemoRad1"), CLAY_STRING("Jensen Huang"), RadioChoice == 1)) RadioChoice = 1;
}

static inline void cui_showcase_tabs_cards(float Dt) {
    (void)Dt;
    static int TabIdx = 0;
    static const Clay_String TabLabels[] = {
        CLAY_STRING_CONST("General"),
        CLAY_STRING_CONST("Details"),
        CLAY_STRING_CONST("Notes")
    };

    cui_tabs(CLAY_ID("DemoTabs"), TabLabels, 3, &TabIdx);

    CUI_CARD(CLAY_ID("DemoTitledCard"), TabLabels[TabIdx], 0.0f) {
        if (TabIdx == 0) {
            cui_text(CLAY_STRING("General tab content inside a titled CUI_CARD."));
        } else if (TabIdx == 1) {
            cui_text(CLAY_STRING("Details tab content with secondary metadata."));
        } else {
            cui_text(CLAY_STRING("Notes tab content for miscellaneous information."));
        }
    }

    CUI_CARD(CLAY_ID("DemoUntitledCard"), CLAY_STRING(""), 0.0f) {
        cui_text(CLAY_STRING("Untitled CUI_CARD (pass empty string to omit header & divider)."));
    }
}



static inline void cui_showcase_inputs(float Dt) {
    static int ComboIdx = 0;
    static int ListIdx = 1;
    static char TextBuf[64] = "Editable text";

    static const Clay_String Options[] = {
        CLAY_STRING_CONST("Option Alpha"),
        CLAY_STRING_CONST("Option Beta"),
        CLAY_STRING_CONST("Option Gamma"),
        CLAY_STRING_CONST("Option Delta")
    };

    cui_combo(CLAY_ID("DemoCombo"), CLAY_STRING("Dropdown Combo:"), Options, 4, &ComboIdx);

    cui_separator();

    cui_text(CLAY_STRING("Single-Line Text Input (click to focus & type):"));
    cui_text_input(CLAY_ID("DemoTextInput"), CLAY_STRING("Type something..."), TextBuf, sizeof(TextBuf), Dt);

    cui_separator();

    cui_text(CLAY_STRING("Single-Select Listbox:"));
    cui_listbox(CLAY_ID("DemoListbox"), Options, 4, &ListIdx);
}


static inline void cui_showcase_tables_scroll(float Dt) {
    (void)Dt;
    static int SelRow = 0;
    static const cui_column Cols[3] = {
        { CLAY_STRING_CONST("Item Name"), CLAY_SIZING_GROW(0) },
        { CLAY_STRING_CONST("Category"),  CLAY_SIZING_FIXED(120) },
        { CLAY_STRING_CONST("Status"),    CLAY_SIZING_FIXED(90) }
    };
    const Clay_String Rows[3][3] = {
        { CLAY_STRING_CONST("Row Alpha"), CLAY_STRING_CONST("Primary"),   CLAY_STRING_CONST("Ready") },
        { CLAY_STRING_CONST("Row Beta"),  CLAY_STRING_CONST("Secondary"), CLAY_STRING_CONST("Active") },
        { CLAY_STRING_CONST("Row Gamma"), CLAY_STRING_CONST("Archive"),   CLAY_STRING_CONST("Idle") }
    };

    cui_table_begin(CLAY_ID("DemoTable"), Cols, 3);
    for (int r = 0; r < 3; r++) {
        if (cui_table_row(CLAY_IDI_LOCAL("DemoRow", r), Rows[r], r, SelRow == r)) {
            SelRow = r;
        }
    }
    cui_table_end();

    static bool SecOpen = false;
    CUI_COLLAPSIBLE(CLAY_ID("DemoCollapsible"), CLAY_STRING("Collapsible Notes"), &SecOpen) {
        cui_text(CLAY_STRING("Expanded content inside CUI_COLLAPSIBLE."));
    }

    cui_text(CLAY_STRING("Scrollable Container (drag scrollbar on right):"));
    CUI_SCROLL(CLAY_ID("DemoScroll"), 130.0f) {
        CLAY(CLAY_ID("DemoScrollList"), {
            .layout = { .layoutDirection = CLAY_TOP_TO_BOTTOM, .childGap = 4, .sizing = { .width = CLAY_SIZING_GROW(0) } }
        }) {
            static char ScrollBuf[15][48];
            for (int i = 0; i < 15; i++) {
                int Len = CUI_SNPRINTF(ScrollBuf[i], sizeof(ScrollBuf[i]), "Scrollable entry #%02d", i + 1);
                CLAY_TEXT(((Clay_String){ .chars = ScrollBuf[i], .length = Len }), CLAY_TEXT_CONFIG({
                    .fontId = CUI_FONT_ID, .fontSize = 15, .textColor = (i & 1) ? CUI_COL_TEXT : CUI_COL_TEXT_MUTED
                }));
            }
        }
    }
}



static inline void cui_showcase_overlays_split(float Dt) {
    (void)Dt;
    static bool ModalOpen = false;
    static float SplitRatio = 0.45f;

    CLAY(CLAY_ID("OverlayBtnRow"), { .layout = { .layoutDirection = CLAY_LEFT_TO_RIGHT, .childGap = 8 } }) {
        if (cui_button(CLAY_ID("DemoOpenModalBtn"), CLAY_STRING("Open Modal"), false)) {
            ModalOpen = true;
        }
        if (cui_button(CLAY_ID("DemoOpenCtxBtn"), CLAY_STRING("Open Context Menu"), false)) {
            cui_open_context(G_Cui.MouseX, G_Cui.MouseY);
        }
        cui_tooltip(CLAY_ID("DemoOpenCtxBtn"), CLAY_STRING("Right-click anywhere on the panel or click here to open"));
    }

    CUI_SPLIT(CLAY_ID("DemoSplitPane"), &SplitRatio, false, 100.0f, 100.0f) {
        CUI_CARD(CLAY_ID("DemoSplitLeft"), CLAY_STRING("Left Pane"), 0.0f) {
            cui_text(CLAY_STRING("Drag the center divider bar left or right."));
        }
        cui_split_next();
        CUI_CARD(CLAY_ID("DemoSplitRight"), CLAY_STRING("Right Pane"), 0.0f) {
            cui_text(CLAY_STRING("Both panes clip overflow cleanly."));
        }
    }

    CUI_UI_MODAL(CLAY_ID("DemoShowcaseModal"), CLAY_STRING("SAMPLE MODAL"), 360.0f, &ModalOpen) {
        cui_text(CLAY_STRING("Click X, press Escape, or click outside to close."));
        if (cui_button(CLAY_ID("DemoCloseModalBtn"), CLAY_STRING("Close"), false)) {
            ModalOpen = false;
        }
    }

    CUI_CONTEXT_MENU(CLAY_ID("DemoShowcaseCtx"), &G_Cui.CtxOpen, G_Cui.CtxX, G_Cui.CtxY) {
        if (cui_menu_item(CLAY_ID("DemoCtxItem1"), CLAY_STRING("First Action"))) {
            G_Cui.CtxOpen = false;
            cui_toast(CUI_COL_BTN_ACTIVE, 2.0f, "Selected First Action");
        }
        if (cui_menu_item(CLAY_ID("DemoCtxItem2"), CLAY_STRING("Second Action"))) {
            G_Cui.CtxOpen = false;
            cui_toast(CUI_COL_BTN_ACTIVE, 2.0f, "Selected Second Action");
        }
    }
}



// ============================================================================
// PAGE REGISTRY
// ============================================================================

static const cui_showcase_page G_CuiShowcasePages[] = {
    { CLAY_STRING_CONST("1. Buttons, Badges & Themes"),       cui_showcase_basics },
    { CLAY_STRING_CONST("2. Segmented Controls"),             cui_showcase_segmented },
    { CLAY_STRING_CONST("3. Progress Bars & Sliders"),        cui_showcase_sliders },
    { CLAY_STRING_CONST("4. Steppers, Checkboxes & Toggles"), cui_showcase_toggles },
    { CLAY_STRING_CONST("5. Tabs & Cards"),                   cui_showcase_tabs_cards },
    { CLAY_STRING_CONST("6. Combo, Listbox & Text Input"),    cui_showcase_inputs },
    { CLAY_STRING_CONST("7. Table, Collapsible & Scroll"),    cui_showcase_tables_scroll },
    { CLAY_STRING_CONST("8. Split Pane, Modal & Context"),    cui_showcase_overlays_split },
};




// ============================================================================
// SCAFFOLD LAYOUT
// ============================================================================

static inline void cui__showcase_header(int *Page, int PageCount) {
    CLAY(CLAY_ID("ShowcaseHeader"), {
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0) },
            .layoutDirection = CLAY_LEFT_TO_RIGHT,
            .childGap = 6,
            .childAlignment = { .y = CLAY_ALIGN_Y_CENTER }
        }
    }) {
        CLAY(CLAY_ID("TitleWrap"), {
            .layout = { .sizing = { .width = CLAY_SIZING_GROW(0) } }
        }) {
            CLAY_TEXT(G_CuiShowcasePages[*Page].Title, CLAY_TEXT_CONFIG({
                .fontId = CUI_FONT_ID,
                .fontSize = 18,
                .textColor = CUI_COL_TEXT
            }));
        }

        if (cui_button(CLAY_ID("PrevPageBtn"), CLAY_STRING("<"), PageCount <= 1)) {
            *Page = (*Page - 1 + PageCount) % PageCount;
        }
        if (cui_button(CLAY_ID("NextPageBtn"), CLAY_STRING(">"), PageCount <= 1)) {
            *Page = (*Page + 1) % PageCount;
        }
    }
}

static inline Clay_RenderCommandArray CUI_CreateShowcaseLayout(float Dt) {
    Clay_BeginLayout();

    const int PageCount = (int)(sizeof(G_CuiShowcasePages) / sizeof(G_CuiShowcasePages[0]));
    static int Page = 0;

    CLAY(CLAY_ID("ShowcaseRoot"), {
        .backgroundColor = cui_alpha(CUI_COL_BTN_DIS, 255.0f),
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_GROW(0) },
            .childAlignment = { .x = CLAY_ALIGN_X_CENTER, .y = CLAY_ALIGN_Y_CENTER },
            .padding = CLAY_PADDING_ALL(24)
        }
    }) {
        CLAY(CLAY_ID("ShowcaseBox"), {
            .backgroundColor = CUI_COL_PANEL,
            .cornerRadius = CLAY_CORNER_RADIUS(8),
            .border = { .width = { 1, 1, 1, 1, 0 }, .color = CUI_COL_BORDER },
            .layout = {
                .sizing = { .width = CLAY_SIZING_FIXED(600), .height = CLAY_SIZING_FIXED(420) },
                .padding = CLAY_PADDING_ALL(16),
                .childGap = 12,
                .layoutDirection = CLAY_TOP_TO_BOTTOM
            }
        }) {
            cui__showcase_header(&Page, PageCount);
            cui_separator();

            CLAY(CLAY_ID("ShowcaseBody"), {
                .layout = {
                    .sizing = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_GROW(0) },
                    .childGap = 12,
                    .layoutDirection = CLAY_TOP_TO_BOTTOM
                }
            }) {
                G_CuiShowcasePages[Page].Draw(Dt);
            }
        }
    }

    cui_draw_toasts(Dt);
    return Clay_EndLayout(Dt);
}

#pragma once
#include <windows.h>
#include <gdiplus.h>
#include <string>
#include <vector>
#include <functional>

// ============================================================
// UITheme  ― アプリ全体の共通スタイル定数（C++14 対応）
// ============================================================
namespace UITheme {
    // 背景色
    inline Gdiplus::Color BG_DARK()    { return Gdiplus::Color(255,  34,  34,  34); }
    inline Gdiplus::Color BG_PANEL()   { return Gdiplus::Color(255,  45,  45,  45); }
    // ボタン
    inline Gdiplus::Color BTN_NORMAL() { return Gdiplus::Color(255,  80,  80,  80); }
    inline Gdiplus::Color BTN_BLUE()   { return Gdiplus::Color(255,  70, 130, 200); }
    inline Gdiplus::Color BTN_RED()    { return Gdiplus::Color(255, 200,  60,  60); }
    // テキスト
    inline Gdiplus::Color TEXT_WHITE() { return Gdiplus::Color(255, 255, 255, 255); }
    inline Gdiplus::Color TEXT_GRAY()  { return Gdiplus::Color(255, 100, 100, 100); }
    inline Gdiplus::Color TEXT_RED()   { return Gdiplus::Color(255, 255,  80,  80); }
    inline Gdiplus::Color TEXT_GOLD()  { return Gdiplus::Color(255, 255, 215,   0); }
    // ボーダー
    inline Gdiplus::Color BORDER_WHITE()  { return Gdiplus::Color(255, 255, 255, 255); }
    inline Gdiplus::Color BORDER_LIGHT()  { return Gdiplus::Color(255, 200, 200, 200); }
    inline Gdiplus::Color BORDER_GOLD()   { return Gdiplus::Color(255, 255, 215,   0); }
    inline Gdiplus::Color BORDER_SUBTLE() { return Gdiplus::Color(255,  80,  80,  80); }
    // フォント名
    inline const WCHAR* FONT_FAMILY() { return L"Arial"; }
}

// ============================================================
// UIButton  ― ラベル付き矩形ボタン
// ============================================================
class UIButton {
public:
    Gdiplus::RectF rect;
    std::wstring   label;
    Gdiplus::Color bgColor;
    Gdiplus::Color textColor;
    Gdiplus::Color borderColor;
    float          borderWidth = 1.0f;
    float          fontSize    = 18.0f;

    //**************************
    //*  IN    :なし
    //*  OUT   :なし
    //*  ABOUT :デフォルトコンストラクタ。デフォルトの色を設定する。
    //**************************
    UIButton()
        : bgColor(UITheme::BTN_NORMAL()),
          textColor(UITheme::TEXT_WHITE()),
          borderColor(UITheme::BORDER_WHITE()) {}

    //**************************
    //*  IN    :Gdiplus::RectF r, std::wstring lbl, Gdiplus::Color bg
    //*  OUT   :なし
    //*  ABOUT :矩形・ラベル・背景色を指定して生成する簡易コンストラクタ。
    //**************************
    UIButton(Gdiplus::RectF r, std::wstring lbl,
             Gdiplus::Color bg = UITheme::BTN_NORMAL())
        : rect(r), label(std::move(lbl)), bgColor(bg),
          textColor(UITheme::TEXT_WHITE()),
          borderColor(UITheme::BORDER_WHITE()) {}

    //**************************
    //*  IN    :Gdiplus::Graphics& g
    //*  OUT   :void
    //*  ABOUT :ボタンを描画する（背景塗り・枠・ラベルテキスト）。
    //**************************
    void Draw(Gdiplus::Graphics& g) const {
        Gdiplus::SolidBrush bg(bgColor);
        Gdiplus::Pen        border(borderColor, borderWidth);
        g.FillRectangle(&bg, rect);
        g.DrawRectangle(&border, rect.X, rect.Y, rect.Width, rect.Height);

        Gdiplus::FontFamily  ff(UITheme::FONT_FAMILY());
        Gdiplus::Font        f(&ff, fontSize, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        Gdiplus::SolidBrush  tb(textColor);
        Gdiplus::StringFormat fmt;
        fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
        fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(label.c_str(), -1, &f, rect, &fmt, &tb);
    }

    //**************************
    //*  IN    :int mx, int my (マウス座標)
    //*  OUT   :bool  ヒットすれば true
    //*  ABOUT :マウス座標がボタン矩形内に収まっているか判定する。
    //**************************
    bool HitTest(int mx, int my) const {
        return mx >= rect.X && mx <= rect.X + rect.Width &&
               my >= rect.Y && my <= rect.Y + rect.Height;
    }

    //**************************
    //*  IN    :float mx, float my (float マウス座標)
    //*  OUT   :bool
    //*  ABOUT :float 座標版のヒットテスト。
    //**************************
    bool HitTest(float mx, float my) const {
        return mx >= rect.X && mx <= rect.X + rect.Width &&
               my >= rect.Y && my <= rect.Y + rect.Height;
    }
};

// ============================================================
// UILabel  ― 単純テキスト表示コンポーネント
// ============================================================
class UILabel {
public:
    Gdiplus::RectF rect;
    std::wstring   text;
    Gdiplus::Color color;
    float          fontSize = 18.0f;
    bool           bold     = false;
    Gdiplus::StringAlignment hAlign = Gdiplus::StringAlignmentCenter;
    Gdiplus::StringAlignment vAlign = Gdiplus::StringAlignmentCenter;

    //**************************
    //*  IN    :なし
    //*  OUT   :なし
    //*  ABOUT :デフォルトコンストラクタ。
    //**************************
    UILabel() : color(UITheme::TEXT_WHITE()) {}

    //**************************
    //*  IN    :Gdiplus::RectF r, std::wstring t, float fs, bool b
    //*  OUT   :なし
    //*  ABOUT :矩形・テキスト・フォントサイズ・ボールドを指定して生成する。
    //**************************
    UILabel(Gdiplus::RectF r, std::wstring t, float fs = 18.0f, bool b = false)
        : rect(r), text(std::move(t)), color(UITheme::TEXT_WHITE()), fontSize(fs), bold(b) {}

    //**************************
    //*  IN    :Gdiplus::Graphics& g
    //*  OUT   :void
    //*  ABOUT :ラベルテキストを描画する。
    //**************************
    void Draw(Gdiplus::Graphics& g) const {
        Gdiplus::FontFamily ff(UITheme::FONT_FAMILY());
        int style = bold ? Gdiplus::FontStyleBold : Gdiplus::FontStyleRegular;
        Gdiplus::Font       f(&ff, fontSize, style, Gdiplus::UnitPixel);
        Gdiplus::SolidBrush tb(color);
        Gdiplus::StringFormat fmt;
        fmt.SetAlignment(hAlign);
        fmt.SetLineAlignment(vAlign);
        g.DrawString(text.c_str(), -1, &f, rect, &fmt, &tb);
    }
};

// ============================================================
// UIPanel  ― 背景パネル（ヘッダー/フッター/ダイアログ背景）
// ============================================================
class UIPanel {
public:
    Gdiplus::RectF rect;
    Gdiplus::Color bgColor;
    Gdiplus::Color borderColor;
    float          borderWidth = 0.0f;

    //**************************
    //*  IN    :なし
    //*  OUT   :なし
    //*  ABOUT :デフォルトコンストラクタ。
    //**************************
    UIPanel()
        : bgColor(UITheme::BG_PANEL()),
          borderColor(Gdiplus::Color(0, 0, 0, 0)) {}

    //**************************
    //*  IN    :Gdiplus::RectF r, Gdiplus::Color bg, Gdiplus::Color border, float bw
    //*  OUT   :なし
    //*  ABOUT :矩形・背景色・枠色・枠幅を指定して生成する。
    //**************************
    UIPanel(Gdiplus::RectF r,
            Gdiplus::Color bg     = UITheme::BG_PANEL(),
            Gdiplus::Color border = Gdiplus::Color(0,0,0,0),
            float bw = 0.0f)
        : rect(r), bgColor(bg), borderColor(border), borderWidth(bw) {}

    //**************************
    //*  IN    :Gdiplus::Graphics& g
    //*  OUT   :void
    //*  ABOUT :パネル背景と枠を描画する。
    //**************************
    void Draw(Gdiplus::Graphics& g) const {
        Gdiplus::SolidBrush bg(bgColor);
        g.FillRectangle(&bg, rect);
        if (borderWidth > 0.0f) {
            Gdiplus::Pen pen(borderColor, borderWidth);
            g.DrawRectangle(&pen, rect.X, rect.Y, rect.Width, rect.Height);
        }
    }
};

// ============================================================
// UIDialog  ― 確認ダイアログ（タイトル・メッセージ・ボタン一覧）
// ============================================================
class UIDialog {
public:
    UIPanel               background;
    UILabel               message;
    std::vector<UIButton> buttons;
    bool                  visible = false;

    //**************************
    //*  IN    :なし
    //*  OUT   :なし
    //*  ABOUT :デフォルトコンストラクタ。
    //**************************
    UIDialog() = default;

    //**************************
    //*  IN    :Gdiplus::Graphics& g
    //*  OUT   :void
    //*  ABOUT :ダイアログ全体を描画する。visible が false の場合は何もしない。
    //**************************
    void Draw(Gdiplus::Graphics& g) const {
        if (!visible) return;
        background.Draw(g);
        message.Draw(g);
        for (const auto& btn : buttons) btn.Draw(g);
    }

    //**************************
    //*  IN    :int mx, int my (マウス座標)
    //*  OUT   :int  クリックされたボタンのインデックス、なければ -1
    //*  ABOUT :ダイアログ内どのボタンがクリックされたかを返す。
    //**************************
    int HitTest(int mx, int my) const {
        if (!visible) return -1;
        for (int i = 0; i < (int)buttons.size(); ++i) {
            if (buttons[i].HitTest(mx, my)) return i;
        }
        return -1;
    }
};

#pragma once
#include <string>
#include <vector>
#include <windows.h>
#include "Piece.h"

//**************************
//*  IN    :なし
//*  OUT   :なし
//*  ABOUT :パズルのセーブデータを保持する構造体。
//*          PuzzleManager と PuzzleSerializer 間でデータを受け渡す。
//**************************
struct PuzzleSaveData {
    int cols;
    int rows;
    int originalWidth;
    int originalHeight;
    float zoom;
    float panX;
    float panY;
    std::wstring imagePath;
    std::vector<Piece> pieces;
};

//**************************
//*  IN    :なし
//*  OUT   :なし
//*  ABOUT :パズルデータのファイル保存・読み込みを専門に担う静的クラス。
//*          PuzzleManager からデータ永続化の責務を分離する。
//**************************
class PuzzleSerializer {
public:
    //**************************
    //*  IN    :const PuzzleSaveData& data  保存するデータ
    //*  OUT   :bool  保存成功で true、失敗で false
    //*  ABOUT :現在のプレイ状況をバイナリファイル（save.dat）に保存する。
    //**************************
    static bool Save(const PuzzleSaveData& data);

    //**************************
    //*  IN    :PuzzleSaveData& outData  読み込み結果を格納する構造体
    //*  OUT   :bool  読み込み成功で true、失敗で false
    //*  ABOUT :保存ファイル（save.dat）からプレイ状況を読み込む。
    //*          マジックナンバーの検証を行い、不正ファイルは拒否する。
    //**************************
    static bool Load(PuzzleSaveData& outData);

    //**************************
    //*  IN    :なし
    //*  OUT   :void
    //*  ABOUT :セーブデータファイル（save.dat）を削除する。
    //**************************
    static void Delete();

    //**************************
    //*  IN    :なし
    //*  OUT   :bool  ファイルが存在すれば true
    //*  ABOUT :セーブデータファイル（save.dat）が存在するか確認する。
    //**************************
    static bool Exists();

private:
    // バイナリファイルのヘッダー構造体（内部実装用）
    struct Header {
        unsigned int magic;        // 識別マジックナンバー ('PUZZ')
        int cols, rows;
        int originalWidth, originalHeight;
        float zoom, panX, panY;
        int pieceCount;
        int imagePathLength;       // wchar_t 単位の文字数
    };

    static constexpr unsigned int MAGIC = 0x50555A5A; // 'PUZZ'
    static constexpr const wchar_t* SAVE_PATH = L"save.dat";
};

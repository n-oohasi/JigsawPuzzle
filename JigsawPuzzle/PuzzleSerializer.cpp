#include "PuzzleSerializer.h"
#include <fstream>

//**************************
//*  IN    :const PuzzleSaveData& data
//*  OUT   :bool
//*  ABOUT :PuzzleSaveData の内容をバイナリファイル（save.dat）に書き出す。
//*          ヘッダー → 画像パス → ピース配列 の順に書く。
//**************************
bool PuzzleSerializer::Save(const PuzzleSaveData& data) {
    if (data.pieces.empty()) return false;

    std::ofstream out(SAVE_PATH, std::ios::binary);
    if (!out) return false;

    Header h;
    h.magic           = MAGIC;
    h.cols            = data.cols;
    h.rows            = data.rows;
    h.originalWidth   = data.originalWidth;
    h.originalHeight  = data.originalHeight;
    h.zoom            = data.zoom;
    h.panX            = data.panX;
    h.panY            = data.panY;
    h.pieceCount      = static_cast<int>(data.pieces.size());
    h.imagePathLength = static_cast<int>(data.imagePath.size());

    out.write(reinterpret_cast<const char*>(&h), sizeof(Header));

    if (h.imagePathLength > 0) {
        out.write(reinterpret_cast<const char*>(data.imagePath.data()),
                  h.imagePathLength * sizeof(wchar_t));
    }

    out.write(reinterpret_cast<const char*>(data.pieces.data()),
              h.pieceCount * sizeof(Piece));

    return out.good();
}

//**************************
//*  IN    :PuzzleSaveData& outData
//*  OUT   :bool
//*  ABOUT :バイナリファイル（save.dat）を読み込み、outData に格納する。
//*          マジックナンバーが一致しない場合は false を返す。
//**************************
bool PuzzleSerializer::Load(PuzzleSaveData& outData) {
    std::ifstream in(SAVE_PATH, std::ios::binary);
    if (!in) return false;

    Header h;
    in.read(reinterpret_cast<char*>(&h), sizeof(Header));
    if (!in || h.magic != MAGIC) return false;

    outData.cols           = h.cols;
    outData.rows           = h.rows;
    outData.originalWidth  = h.originalWidth;
    outData.originalHeight = h.originalHeight;
    outData.zoom           = h.zoom;
    outData.panX           = h.panX;
    outData.panY           = h.panY;

    if (h.imagePathLength > 0) {
        outData.imagePath.resize(h.imagePathLength);
        in.read(reinterpret_cast<char*>(&outData.imagePath[0]),
                h.imagePathLength * sizeof(wchar_t));
    } else {
        outData.imagePath.clear();
    }

    outData.pieces.resize(h.pieceCount);
    in.read(reinterpret_cast<char*>(outData.pieces.data()),
            h.pieceCount * sizeof(Piece));

    return in.good() || in.eof(); // EOF は正常終了
}

//**************************
//*  IN    :なし
//*  OUT   :void
//*  ABOUT :セーブデータファイル（save.dat）を削除する。
//**************************
void PuzzleSerializer::Delete() {
    DeleteFileW(SAVE_PATH);
}

//**************************
//*  IN    :なし
//*  OUT   :bool
//*  ABOUT :セーブデータファイル（save.dat）が存在するか確認する。
//**************************
bool PuzzleSerializer::Exists() {
    DWORD attr = GetFileAttributesW(SAVE_PATH);
    return (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY));
}

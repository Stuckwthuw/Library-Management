#include "../../DauSach.h"
#include "../../DanhMucSach.h"
#include <cassert>
#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>

namespace {
// Đọc đúng toàn bộ các dòng trong file (không dùng vector theo ràng buộc môn học).
int docCacDong(const char *path,std::string *lines,int maxLines) {
    std::ifstream in(path);assert(in);
    int count=0;std::string line;
    while(std::getline(in,line)) {
        if(!line.empty()&&line.back()=='\r')line.pop_back();
        assert(count<maxLines);
        lines[count++]=line;
    }
    return count;
}
void ghiThu(const char *path,const char *text) {
    std::ofstream out(path,std::ios::binary);out<<text;out.close();assert(out);
}
}
int main() {
    std::unique_ptr<DanhSachDauSach> ds(new DanhSachDauSach{}),loaded(new DanhSachDauSach{});
    std::unique_ptr<DauSach> d1(new DauSach{});
    std::strcpy(d1->ISBN,"CS101");std::strcpy(d1->tenSach,"Cấu trúc | dữ liệu 100%");
    std::strcpy(d1->tacGia,"Nguyễn Văn An");std::strcpy(d1->theLoai,"Tin học");
    d1->soTrang=300;d1->namXuatBan=2025;
    assert(themBanSao(*d1,2,"Kệ A1"));assert(themDauSach(*ds,d1.get()));d1.release();
    assert(capNhatTrangThaiSach(ds->nodes[0]->dms,1));

    std::unique_ptr<DauSach> d2(new DauSach{});
    std::strcpy(d2->ISBN,"CT202");std::strcpy(d2->tenSach,"Giải tích 1");
    std::strcpy(d2->tacGia,"Trần Thị Bình");std::strcpy(d2->theLoai,"Toán học");
    d2->soTrang=250;d2->namXuatBan=2024;
    assert(themDauSach(*ds,d2.get()));d2.release(); // Đầu sách 0 bản sao

    assert(ghiDauSach(*ds,"books.txt"));
    std::string lines[4];
    assert(docCacDong("books.txt",lines,4)==3);
    assert(lines[0]=="DAUSACH_V1 | 2");
    assert(lines[1].find("CS101 | ")==0);
    assert(lines[1].find("%7C")!=std::string::npos&&lines[1].find("%25")!=std::string::npos);
    assert(lines[2]=="CT202 | Giải tích 1 | 250 | Trần Thị Bình | 2024 | Toán học | 0");

    assert(docDauSach(*loaded,"books.txt")&&loaded->n==2);
    assert(!std::strcmp(ds->nodes[0]->tenSach,loaded->nodes[0]->tenSach));
    assert(demSoLuongDMS(loaded->nodes[0]->dms)==2);
    assert(loaded->nodes[0]->dms->data.trangThai==1);
    assert(demSoLuongDMS(loaded->nodes[1]->dms)==0);

    // File sai (gồm cả định dạng 1 dòng cũ và sai số dòng/số trường) không được làm mất danh sách hiện có.
    const char *badCases[] = {
        "DAUSACH_V1\n0\n",
        "DAUSACH_V1 | 1 | CS101 | A | 100 | B | 2025 | C | 0\n",
        "DAUSACH_V1 | 0 |",
        "DAUSACH_V1 | 0 | EXTRA",
        "DAUSACH_V1 | %XX",
        "DAUSACH_V1 | 0\n\n",
        "DAUSACH_V1 | 2\nCS101 | A | 100 | B | 2025 | C | 0\n",
        "DAUSACH_V1 | 0\nCS101 | A | 100 | B | 2025 | C | 0\n",
        "DAUSACH_V1 | 1\nCS101 | A | 100 | B | 2025 | C | 0 | EXTRA\n",
        "DAUSACH_V1 | 1\n\nCS101 | A | 100 | B | 2025 | C | 0\n"
    };
    for(const char *bad: badCases) {
        ghiThu("bad.txt",bad);assert(!docDauSach(*loaded,"bad.txt")&&loaded->n==2);
    }

    // Chấp nhận CRLF hợp lệ trên Windows.
    ghiThu("crlf-empty.txt","DAUSACH_V1 | 0\r\n");
    assert(docDauSach(*loaded,"crlf-empty.txt")&&loaded->n==0);

    DanhSachDauSach empty{};assert(ghiDauSach(empty,"empty-books.txt"));
    assert(docCacDong("empty-books.txt",lines,4)==1&&lines[0]=="DAUSACH_V1 | 0");
    assert(docDauSach(*loaded,"empty-books.txt")&&loaded->n==0);

    giaiPhongDauSach(*ds);giaiPhongDauSach(*loaded);
    std::cout<<"PASS: moi dau sach mot dong, UTF-8, ky tu |/%, 0 ban sao, CRLF, file rong va file loi.\n";
}

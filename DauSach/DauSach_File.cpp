#include "../DauSach.h"
#include "../DanhMucSach.h"
#include "../FileUtils.h"
#include <memory>
#include <cstdlib>

namespace {
// Đọc một dòng từ file, chấp nhận xuống dòng CRLF nhưng chặn ký tự '\r' lạc giữa dòng.
bool docMotDong(std::ifstream &input,std::string &line) {
    if(!std::getline(input,line))return false;
    if(!line.empty()&&line.back()=='\r')line.pop_back();
    return line.find('\r')==std::string::npos;
}
}

// Ghi dữ liệu đầu sách: dòng 1 là "DAUSACH_V1 | <soDauSach>",
// mỗi dòng tiếp theo là trọn bộ một đầu sách kèm toàn bộ bản sao DMS của nó.
// Ghi qua file tạm (.tmp) rồi thay thế file đích để tránh hỏng file nếu lỗi giữa chừng.
bool ghiDauSach(const DanhSachDauSach &ds,const char *path) {
    std::ostringstream content;
    content<<"DAUSACH_V1 | "<<ds.n<<'\n';
    for(int i=0;i<ds.n;++i) {
        const DauSach &d=*ds.nodes[i];
        std::ostringstream fields;
        fields<<d.ISBN<<'\n'<<d.tenSach<<'\n'<<d.soTrang<<'\n'<<d.tacGia<<'\n'<<d.namXuatBan<<'\n'<<d.theLoai<<'\n'<<demSoLuongDMS(d.dms)<<'\n';
        for(NodeDMS *p=d.dms;p;p=p->pNext)fields<<p->data.maSach<<'\n'<<p->data.trangThai<<'\n'<<p->data.viTri<<'\n';
        if(!fields||!maHoaDongTruong(content,fields.str()))return false;
        content<<'\n';
    }
    return bool(content)&&ghiDuLieuNhieuDong(content.str(),path);
}

// Đọc dữ liệu đầu sách vào danh sách tạm trước; chỉ khi toàn bộ dòng đều hợp lệ
// mới giải phóng danh sách cũ và thay thế để tránh mất dữ liệu khi file lỗi.
bool docDauSach(DanhSachDauSach &ds,const char *path) {
    std::ifstream input(path);if(!input)return false;
    std::string line,headerFields,extra;
    if(!docMotDong(input,line)||!tachDongTruong(line,headerFields))return false;
    std::istringstream hin(headerFields);std::string tag;int n;
    // Dòng header phải có đúng 2 trường: phiên bản và số lượng đầu sách.
    if(!std::getline(hin,tag)||tag!="DAUSACH_V1"||!docSo(hin,n)||n<0||n>MAX_DAUSACH||std::getline(hin,extra))return false;
    std::unique_ptr<DanhSachDauSach> tmp(new DanhSachDauSach{});
    try {
        for(int i=0;i<n;++i) {
            std::string bookFields;
            if(!docMotDong(input,line)||!tachDongTruong(line,bookFields))throw 1;
            std::istringstream in(bookFields);
            std::unique_ptr<DauSach> d(new DauSach{});int count;
            if(!docChuoi(in,d->ISBN)||std::strpbrk(d->ISBN,"_ \t")||!docChuoi(in,d->tenSach)||!docSo(in,d->soTrang)||d->soTrang<1||
               !docChuoi(in,d->tacGia)||!docSo(in,d->namXuatBan)||d->namXuatBan<1||!docChuoi(in,d->theLoai)||!docSo(in,count)||count<0)
                throw 1;
            if(!themDauSach(*tmp,d.get()))throw 1;
            DauSach *added=d.release();NodeDMS *tail=nullptr;
            for(int j=0;j<count;++j){
                DanhMucSach item{};
                if(!docChuoi(in,item.maSach)||!docSo(in,item.trangThai)||item.trangThai<0||item.trangThai>2||!docChuoi(in,item.viTri))throw 1;
                const std::string prefix=std::string(added->ISBN)+"_";
                if(std::string(item.maSach).compare(0,prefix.size(),prefix)!=0)throw 1;
                char *end=nullptr;long k=std::strtol(item.maSach+prefix.size(),&end,10);
                if(!end||*end||k<1||k>2147483647L||sinhMaSach(added->ISBN,static_cast<int>(k))!=item.maSach||timKiemDMS(added->dms,item.maSach))throw 1;
                NodeDMS *p=taoNodeDMS(item.maSach,item.trangThai,item.viTri);
                if(tail)tail->pNext=p;else added->dms=p;tail=p;
            }
            // Không chấp nhận trường dư trên cùng dòng đầu sách.
            if(std::getline(in,extra))throw 1;
        }
        // Không chấp nhận dòng dư (kể cả dòng trống) hoặc lỗi I/O sau n dòng đầu sách.
        if(std::getline(input,line)||input.bad())throw 1;
    } catch (...) {giaiPhongDauSach(*tmp);return false;}
    giaiPhongDauSach(ds);ds=*tmp;voHieuChiMucISBN();return true;
}

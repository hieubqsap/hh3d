# Khảo sát kỹ thuật (31/12/2026)

## Website

Nguồn: https://hoathinh3d.si/muc-than-ky
Kết quả đọc trang công khai: tên phim Mục Thần Ký (Mu Shen Ji), năm 2024, hiển thị 115 tập đã đăng, thông báo tập kế tiếp 116, dự kiến 130 tập, có lựa chọn Việt Sub và 4K Việt Sub VIP. Đây là thông tin tại lúc khảo sát, không bảo đảm số tập hiện tại.

Các trang tập Việt Sub công khai được lập chỉ mục theo dạng:
- https://hoathinh3d.si/xem-phim-muc-than-ky/tap-1-sv1.html
- https://hoathinh3d.si/xem-phim-muc-than-ky/tap-87-sv1.html

Provider chỉ GET trang danh mục, parse anchor href khớp host/path chính xác, deduplicate, sort giảm dần. Không truy cập trang tập để lấy video. Parser chấp nhận absolute hoặc root-relative link có href trong dấu nháy. Nếu site dùng JS tạo danh sách hoặc thay URL, parser có thể cần sửa; cache/snapshot được giữ nguyên khi thất bại. Không dùng endpoint không được công bố, không suy diễn sv2 là URL media.

## Upstream

| Dự án | Quan sát | Quyết định v0.1 |
|---|---|---|
| Switchfin | Client native Jellyfin, build CMake, port libmpv; lớp UI và media riêng | Thiết kế tách catalog, network, player. Không fork hay sao chép UI. |
| NXMP | Media player mpv, FFmpeg, port Switch, có deko3d/HW decode ở một số bản | Dùng API libmpv để thử backend software đơn giản, không hứa HW decode. |
| Borealis | UI C++ hướng tay cầm, NanoVG/Yoga, focus navigation, touch; upstream cảnh báo API/docs còn thay đổi | Hoãn dependency tới khi xác minh toolchain; v0.1 console native. |
| devkitPro/switch-examples | Toolchain libnx, template Makefile, PadState, framebuffer, software keyboard | Dựng build bằng switch_rules; dùng API libnx chuẩn. |

Tài liệu và file đã khảo sát qua chỉ mục web:
- https://github.com/dragonflylee/switchfin
- https://github.com/dragonflylee/switchfin/blob/main/CMakeLists.txt (pkg_search_module MPV trong nhánh cross-compile)
- https://github.com/proconsule/nxmp
- https://github.com/proconsule/nxmp/blob/master/BUILD.md (các port FFmpeg, mpv, deko3d)
- https://github.com/natinusala/borealis
- https://github.com/switchbrew/switch-examples
- https://github.com/switchbrew/libnx/blob/master/nx/include/switch/display/framebuffer.h
- https://github.com/switchbrew/libnx/blob/master/nx/include/switch/applets/swkbd.h
- https://github.com/mpv-player/mpv/blob/master/include/mpv/render.h
- https://hub.docker.com/r/devkitpro/devkita64

Git clone Switchfin không thực hiện được: xác minh chứng chỉ TLS thất bại trong môi trường hiện tại. Không tắt TLS hoặc dùng nguồn tải khác để lách giới hạn. Do đó đây là nghiên cứu tài liệu/file công khai, không phải audit toàn bộ repository hay build upstream.

## Kiến trúc

```
Joy-Con / Software keyboard
           |
     main (libnx)
      /         \
catalog/cache    player interface -> libmpv (optional) -> framebuffer + HOS audio backend
     |
 network (curl TLS) -> public metadata page
```

Media URL chỉ từ input/mapping do người dùng cấu hình. Cả catalog và media cần CA bundle; kiểm tra TLS bật. Player không tự chọn chất lượng/nguồn hoặc chuyển tập, không khai thác hàng rào trả phí. Player software-render RGBX 960x540 để giảm tải sơ bộ, không có benchmark.

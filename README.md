# HH3D NX v0.1 — Nintendo Switch Homebrew

MVP C++17 độc lập, tập trung phim **Mục Thần Ký**. Đây là mã nguồn thử nghiệm, chưa phải NRO đã chạy trên Switch. Không phải ứng dụng chính thức của HH3D, Nintendo, Switchfin hay NXMP.

## Trạng thái

- Catalog: danh mục 115 tập (snapshot công khai ngày 31/12/2026), làm mới từ trang phim bằng HTTPS, lọc đúng link tập Việt Sub sv1, cache trên SD.
- Điều khiển Joy-Con: chọn tập theo lưới, chuyển trang, nhảy đến số tập, ghi nhớ tập đã chọn.
- Player: adapter libmpv với API software rendering và framebuffer libnx; chỉ nhận URL HTTPS MP4/HLS do người dùng cung cấp và có quyền xem. Player là **thử nghiệm chưa biên dịch/kiểm thử phần cứng**.
- Giao diện v0.1 dùng console libnx, tiếng Việt không dấu/tiếng Anh để tránh lỗi font. Không chép giao diện hoặc tài nguyên hình ảnh của website.
- Hai cấu hình build: `PLAYER=0` (catalog, không phát phim); `PLAYER=1` (catalog + player thực nghiệm).
- Không dò URL video trong trang, không tải tài khoản, cookies, khoá, VIP, DRM, server ẩn hoặc chuyển hướng tên miền.
- Không chứa phim, poster, luồng media, mã nguồn thư viện bên thứ ba hoặc NRO giả.

## Build trên máy dev

### 1. Catalog bằng Docker (macOS/Linux)

Cài Docker Desktop/Engine. Tại thư mục có Makefile:

```bash
docker run --rm -v "$PWD:/src" -w /src devkitpro/devkita64:latest make PLAYER=0 -j2
```

Nếu Mac Apple Silicon gặp lỗi kiến trúc, thử thêm `--platform linux/amd64` trước tên image.
Image chính thức: https://hub.docker.com/r/devkitpro/devkita64
Khi build thành công, file ở `HH3D-NX.nro`. Lệnh trên không tạo player.

### 2. Build trên môi trường devkitPro đã cài đặt

Cần devkitA64, switch-tools, libnx, switch-curl, switch-pkg-config, các phụ thuộc TLS/curl. Theo hướng dẫn cài đặt chính thức:
https://devkitpro.org/wiki/Getting_Started

```bash
export DEVKITPRO=/opt/devkitpro
export DEVKITA64="$DEVKITPRO/devkitA64"
export PATH="$DEVKITA64/bin:$DEVKITPRO/tools/bin:$PATH"
# macOS/Linux dùng dkp-pacman; trên MSYS2 dùng pacman nếu phù hợp.
sudo dkp-pacman -S --needed switch-dev switch-curl switch-pkg-config
make PLAYER=0 -j2
```

### 3. Player (cần libmpv port dành riêng cho Switch)

Không dùng libmpv desktop x86_64/arm64 macOS. Cần bản libmpv tĩnh AArch64 Switch, có API `MPV_RENDER_API_TYPE_SW`, FFmpeg video decoder H.264, network TLS/HLS/MP4 và audio backend HOS; pkg-config phải khai báo đủ thư viện phụ thuộc.

Tham khảo hướng dẫn upstream [Switchfin](https://github.com/dragonflylee/switchfin) và [NXMP BUILD](https://github.com/proconsule/nxmp/blob/master/BUILD.md). Switchfin sử dụng gói switch-libmpv; gói này có thể không có trong repo devkitPro tiêu chuẩn. Dùng bản port đã xác minh nguồn và tương thích SDK; v0.1 không tự động tải binary bên thứ ba hoặc thay đổi kho pacman.

```bash
PKG="$DEVKITPRO/portlibs/switch/bin/aarch64-none-elf-pkg-config"
"$PKG" --modversion mpv
"$PKG" --static --libs mpv libcurl
make clean
make PLAYER=1 -j2
```

Nếu pkg-config nằm ở chỗ khác, truyền `PKG_CONFIG=/path/to/aarch64-none-elf-pkg-config` khi make.

Lưu ý: API software render có thể không được hỗ trợ trong một số bản port tối ưu deko3d. Nếu vậy, cần thay backend render của `source/player.cpp` bằng OpenGL hoặc deko3d tương ứng; không được coi bản này đã tương thích. Cần kiểm tra giới hạn RAM, âm thanh và hiệu năng trên thiết bị thật. Không phân phối NRO liên kết libmpv/FFmpeg cho đến khi kiểm tra giấy phép cụ thể của cấu hình thư viện, cung cấp notices/mã nguồn tương ứng khi giấy phép yêu cầu.

### 4. GitHub Actions

Tạo repository GitHub (private nếu muốn), copy toàn bộ thư mục này **bao gồm .github**, commit/push. Workflow `.github/workflows/build.yml` chạy:

- Host tests: kiểm tra C++ catalog và biên dịch network.
- Catalog: sử dụng image devkitPro chính thức; xuất artifact **HH3D-NX-catalog** chứa .nro.
- Experimental player: vào Actions → HH3D NX build → Run workflow, truyền `player_image` là tên image devkitA64 đáng tin cậy mà bạn chuẩn bị sẵn có Switch libmpv tương thích. Job xuất artifact **HH3D-NX-experimental-player** nếu build thành công.

Workflow chưa được chạy remote vì chưa có repository đích và môi trường hiện tại không có Docker/SDK. Có thể pin image bằng digest sau khi xác minh build.

## Cài và sử dụng trên Nintendo Switch

Chỉ dùng máy đã hỗ trợ Homebrew. Không có bước cài CFW trong project này.

1. Chép NRO đã build vào `sd:/switch/hh3dnx/HH3D-NX.nro`.
2. Tải CA bundle Mozilla từ https://curl.se/docs/caextract.html (file cacert.pem) và chép cùng thư mục. Không tắt kiểm tra TLS.
3. Mở Homebrew Menu với title takeover/application mode để có RAM phù hợp cho playback, thay vì chạy trong applet hạn chế bộ nhớ.
4. Mở HH3D NX. Danh sách offline có sẵn ngay cả khi mất mạng. Nhấn Y để thử cập nhật từ trang công khai.
5. Nếu chạy bản PLAYER=1, chọn tập, nhấn X để nhập URL HTTPS trực tiếp từ dịch vụ của bạn hoặc nguồn có quyền xem; URL nhập chỉ giữ trong RAM. Nhấn A để phát.
6. Có thể cấu hình trước file `sd:/switch/hh3dnx/sources.tsv`: số tập, ký tự tab thật, URL media trực tiếp. File mẫu `sd-card/switch/hh3dnx/sources.example.tsv` chỉ chứa ví dụ đã comment, không phải nguồn phát thực.

Ví dụ cấu trúc TSV (tự thay URL giả định bằng URL được phép):

```text
1	https://example.org/your-authorized-video.mp4
2	https://example.org/your-authorized-stream.m3u8
```

Không chứa mật khẩu trong URL. Nếu có signed URL, lưu ý file TSV trên SD là văn bản thuần; không chia sẻ/commit file này. Không nhập URL từ trang phim thông thường vì đó không phải URL video. Nếu nguồn HTTPS không hỗ trợ truy cập trực tiếp, cần API chính thức hoặc quyền từ bên cung cấp.

| Nút | Catalog | Player |
|---|---|---|
| D-pad | Di chuyển | Trái/phải tua 10 giây, lên/xuống âm lượng |
| L / R | Chuyển trang | Tua -/+60 giây |
| A | Phát nguồn đã cấu hình | Play/pause |
| X | Nhập URL | - |
| Y | Làm mới danh mục | - |
| ZR | Nhập số tập | - |
| B / + | Thoát app | Trở về catalog |

`catalog.txt` là cache số tập; `recent.txt` lưu số tập đã chọn, không phải timestamp xem phim. Không tải media về SD. Làm mới mạng đồng bộ có timeout tối đa 12 giây; trong thời gian này UI không nhận nút.

## Kiểm thử

```bash
bash tests/run.sh
bash tests/run.sh --live # gọi riêng trang danh mục; không tải video
```

Chạy trên máy có compiler C++17, pkg-config, libcurl development package.
Xem `docs/RESEARCH.md` và `docs/TESTING.md` để biết nguồn tham khảo, giới hạn và kết quả đã thực hiện.

## Cấu trúc

```
source/
  catalog.cpp       # parser metadata, snapshot, cache, URL validator
  network.cpp       # libcurl HTTPS, TLS, timeout, giới hạn 4 MiB
  main.cpp          # libnx Joy-Con, keyboard, console, SD storage
  player.cpp        # libmpv + framebuffer (tùy chọn)
include/            # interface giữa các module
tests/              # host tests + live network probe
sd-card/            # ví dụ cấu hình
.github/workflows/  # CI build
```

## Hướng phát triển

1. Cross-compile catalog; chạy Switch thật, xác nhận bàn phím, SD, TLS.
2. Build player với một port libmpv duy nhất được pin phiên bản; kiểm thử stream H.264 480p/720p có quyền truy cập; sửa backend nếu cần.
3. Tích hợp render deko3d / hardware decode và Borealis fork tương thích, thêm font Unicode, OSD, resume timestamp.
4. Thêm catalog nhiều phim và tìm kiếm khi có API hoặc nguồn metadata được phép.

# Kiểm thử v0.1

## Kết quả đã thực hiện trong môi trường tạo project

| Kiểm thử | Kết quả |
|---|---|
| Biên dịch và chạy unit test C++17 trên host với g++ -Wall -Wextra -Werror | PASS |
| Parser: link tương đối/tuyệt đối, lọc sv khác, host khác, invalid ID, dedupe, sort, HTML giả lập | PASS |
| Snapshot 115 tập và cache | PASS |
| URL HTTPS và nguồn TSV | PASS |
| Biên dịch network probe với libcurl trên host | PASS |
| GET metadata live | FAIL: SSL peer certificate or SSH remote key was not OK |
| Git ls-remote Switchfin | FAIL: SSL certificate problem: self-signed certificate in certificate chain |
| make PLAYER=0 | BLOCKED: DEVKITPRO is not set |
| make PLAYER=1 | BLOCKED: DEVKITPRO is not set |
| Docker | BLOCKED: docker command not found |
| NRO được tạo/validate | NOT RUN: không có toolchain |
| GitHub Actions thực thi | NOT RUN: chưa có repository đích |
| Playback, audio, HLS, MP4, RAM, Joy-Con, keyboard, Dock/Handheld trên Switch | NOT RUN: không có thiết bị và SDK/player port |

Không giả lập kết quả cross-compile; host tests không đảm bảo Switch ABI. HTML fixture được viết tay từ cấu trúc link được lập chỉ mục, không phải HTML raw tải được từ site. TLS không bị vô hiệu hóa để vượt lỗi môi trường.

## Checklist trên Switch

1. Build catalog NRO, copy qua SD, mở trong application mode. Verify menu, grid, latest 115 offline, page, ZR, thoát.
2. Với CA bundle đúng, Y refresh; nếu lỗi, xác minh offline/cache vẫn hiện. Xác minh cache lưu khi mở lại.
3. Build experimental player với libmpv port; chọn URL video H.264/AAC MP4 480p HTTPS do bạn sở hữu hoặc nguồn có quyền xem. A play, B back, pause, seek, volume.
4. Thử HLS VOD tương tự; kiểm tra EOF, timeout, TLS sai, nguồn 404, mất Wi-Fi.
5. Kiểm tra audio HOS, frame pacing, resolution, nhiệt và RAM trong dock/handheld, chạy >15 phút. Không coi bản software đủ hiệu năng khi chưa đo.
6. Kiểm tra khi player trả về catalog nhiều lần và khi HOME/exit.
7. Nếu lỗi SW backend, cần chuyển sang render backend mà bản port hỗ trợ. Xem kết quả lỗi build đầy đủ trước khi chọn cấu hình thư viện.

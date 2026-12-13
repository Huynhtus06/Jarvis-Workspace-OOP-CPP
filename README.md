# Jarvis Workspace 3D (OOP C++ & Godot 4)

Đồ án môn **Lập trình hướng đối tượng (PHY10609)** — Không gian làm việc 3D tương tác lấy cảm hứng từ hệ thống J.A.R.V.I.S, xây dựng lõi xử lý bằng **C++ (GDExtension)** trên **Godot Engine 4** kết hợp nhận diện cử chỉ tay thời gian thực qua **Python (MediaPipe & OpenCV)**.

## Tính năng chính
- **Hall of Armor 3D:** Trưng bày và xoay mô hình giáp 360 độ, phóng to/thu nhỏ và chuyển đổi giữa các bộ giáp bằng cử chỉ bàn tay.
- **Deep Work Pomodoro Timer:** Đồng hồ tập trung tích hợp âm thanh nền (White Noise, Thunderstorm, Alpha Waves), đổi hình nền động và hiệu ứng chuyển cảnh Arc Reactor.
- **Giao tiếp UDP hai chiều:** Truyền nhận dữ liệu cử chỉ thời gian thực giữa Python (`port 5005`) và lõi C++ Godot (`port 5006`).

## Kiến trúc Lập trình hướng đối tượng (OOP)
- **Kế thừa (Inheritance):** Lớp `MainWorkspaceCpp` kế thừa trực tiếp từ lớp `Node3D` của Godot Engine thông qua thư viện `godot-cpp`.
- **Đóng gói (Encapsulation):** Toàn bộ thuộc tính trạng thái 3D, kết nối mạng UDP (`PacketPeerUDP`), bộ đếm thời gian và logic điều khiển giao diện được đóng gói bên trong lớp `MainWorkspaceCpp`.
- **Đa hình (Polymorphism):** Ghi đè (override) các phương thức vòng đời chuẩn `_ready()` và `_process(double delta)` của Engine.

## Sơ đồ luồng dữ liệu & Cấu trúc mã nguồn

```text
[Webcam] ---> [Python: MediaPipe & OpenCV]
                     |  (Gửi gói tin JSON qua UDP - Port 5005)
                     v
[Godot 4 UI] <---> [C++ GDExtension: MainWorkspaceCpp]
                     |  (Đồng bộ trạng thái chế độ qua UDP - Port 5006)
                     v
            [Python Hand Tracker]
```

- `src/main_workspace.h` & `src/main_workspace.cpp`: Định nghĩa và triển khai lớp `MainWorkspaceCpp` (xử lý đồ họa 3D, carousel xoay giáp, âm thanh, UI và nhận gói tin UDP).
- `src/register_types.h` & `src/register_types.cpp`: Đăng ký lớp C++ `MainWorkspaceCpp` vào hệ thống `ClassDB` của Godot Engine thông qua GDExtension.
- `jarvis-workspace/main_workspace.tscn`: Scene chính kết nối các node giao diện 2D và không gian 3D với lõi C++.
- `hand_tracker.py`: Module thị giác máy tính nhận diện 21 điểm khớp bàn tay (Hand Landmarks), phân tích cử chỉ và truyền tọa độ thời gian thực sang C++.

## Bảng điều khiển bằng cử chỉ tay (Hand Gestures)

| Chế độ (Mode) | Cử chỉ bàn tay | Hành động tương ứng trong Jarvis Workspace |
| :--- | :--- | :--- |
| **Hall of Armor** | **Giơ 1 ngón trỏ & Di chuyển** | Rê con trỏ chuột ảo trên màn hình |
| **Hall of Armor** | **Nhấn nhẹ 1 ngón trỏ (Tap)** | Chuyển đổi qua lại giữa các bộ giáp |
| **Hall of Armor** | **Ngón trỏ chạm ngón cái (Pinch)** | Nhấp chuột (Click) chọn các nút chức năng |
| **Hall of Armor** | **Chụm / Mở hai ngón tay** | Phóng to (Zoom In) / Thu nhỏ (Zoom Out) mô hình giáp |
| **Hall of Armor** | **Xòe 5 ngón & Di chuyển ngang** | Xoay vòng trưng bày 360 độ *(đưa tay càng sát rìa màn hình tốc độ xoay càng nhanh)* |
| **Deep Work** | **Giơ 1 ngón trỏ & Di chuyển** | Di chuyển con trỏ chuột ảo trên giao diện |
| **Deep Work** | **Nhấn nhẹ 1 ngón trỏ (Tap)** | Nhấp chuột (Click) điều khiển Timer / Bảng nhạc |
| **Deep Work** | **Giơ 2 ngón (trỏ + giữa) & Lướt** | Cuộn / lướt chọn số phút khi mở bảng **Setting Time** |
| **Deep Work** | **Xòe bàn tay vuốt từ phải sang trái** | Đổi video hình nền (Background) |
| **Deep Work** | **Xòe bàn tay đặt ngang vuốt từ dưới lên trên** | Thoát chế độ tập trung và quay lại **Hall of Armor** |

*(Lưu ý: Hệ thống cũng hỗ trợ thao tác trực tiếp bằng chuột máy tính khi không sử dụng camera).*

## Hướng dẫn chạy chương trình
1. **Chạy module nhận diện tay (Python):**
   - Cài thư viện: `pip install opencv-python mediapipe`
   - Chạy script: `python hand_tracker.py`
2. **Chạy giao diện 3D (Godot 4.3+):**
   - Mở **Godot Engine**, chọn **Import** và trỏ tới file `jarvis-workspace/project.godot`.
   - Nhấn phím **F5** để khởi chạy ứng dụng.

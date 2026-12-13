import cv2
import mediapipe as mp
import socket
import json
import math
import time

# ------------------------------------------------------------------
# CẤU HÌNH UDP HAI CHIỀU (GỬI 5005 -> GODOT | NHẬN 5006 <- GODOT)
# ------------------------------------------------------------------
UDP_IP = "127.0.0.1"
SEND_PORT = 5005
RECV_PORT = 5006

sock_send = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock_recv = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock_recv.bind((UDP_IP, RECV_PORT))
sock_recv.setblocking(False)

current_mode = "LAB"  # "LAB", "LAB_ZOOMED" hoặc "DEEPWORK"

# ------------------------------------------------------------------
# CẤU HÌNH MEDIAPIPE
# ------------------------------------------------------------------
mp_hands = mp.solutions.hands
mp_draw = mp.solutions.drawing_utils
hands_detector = mp_hands.Hands(
    static_image_mode=False,
    max_num_hands=1,
    min_detection_confidence=0.7,
    min_tracking_confidence=0.7
)

def dist_3d(p1, p2):
    return math.hypot(p1.x - p2.x, p1.y - p2.y, p1.z - p2.z)

def dist_2d(p1, p2):
    return math.hypot(p1.x - p2.x, p1.y - p2.y)

# ------------------------------------------------------------------
# BIẾN TRẠNG THÁI CHO CHẾ ĐỘ DEEPWORK
# ------------------------------------------------------------------
is_dragging = False
drag_off_frames = 0
MAX_DRAG_OFF_FRAMES = 5

smooth_x, smooth_y = 0.5, 0.5
ALPHA_DW = 0.35

tap_state = "UP"
tap_start_time = 0.0

is_swiping = False
swipe_start_x = 0.0
swipe_start_time = 0.0
swipe_cooldown_until = 0.0
SWIPE_THRESHOLD = 0.18

# ------------------------------------------------------------------
# BIẾN TRẠNG THÁI CHO CHẾ ĐỘ LAB 3D (HALL OF ARMOR)
# ------------------------------------------------------------------
ALPHA_LAB = 0.42
pinch_latch = False
lab_index_tap_state = "IDLE"
lab_index_down_time = 0.0
TAP_MAX_DURATION = 0.65

# --- BIẾN XÒE 5 NGÓN LÒNG BÀN TAY VUỐT TỪ DƯỚI LÊN (THOÁT DEEPWORK -> LAB) ---
palm_up_tracking = False
palm_start_y = 0.0
palm_cooldown_until = 0.0
PALM_SWIPE_UP_THRESHOLD = 0.16

cap = cv2.VideoCapture(0)
cap.set(cv2.CAP_PROP_FRAME_WIDTH, 1280)
cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 720)

WINDOW_NAME = "JARVIS Dual-Mode Hand Controller"
cv2.namedWindow(WINDOW_NAME, cv2.WINDOW_NORMAL)
cv2.resizeWindow(WINDOW_NAME, 960, 540)

print(f"--- ĐANG CHẠY DUAL-MODE CONTROLLER (SEND:{SEND_PORT} | RECV:{RECV_PORT}) ---")

while cap.isOpened():
    try:
        while True:
            msg, _ = sock_recv.recvfrom(1024)
            decoded = msg.decode("utf-8").strip()
            if decoded in ("LAB", "LAB_ZOOMED", "DEEPWORK") and decoded != current_mode:
                current_mode = decoded
                is_dragging = False
                tap_state = "UP"
                is_swiping = False
                pinch_latch = False
                lab_index_tap_state = "IDLE"
                palm_up_tracking = False
                print(f"=== ĐÃ CHUYỂN CHẾ ĐỘ TRACKER SANG: {current_mode} ===")
    except BlockingIOError:
        pass

    success, frame = cap.read()
    if not success:
        continue

    frame = cv2.flip(frame, 1)
    h, w, _ = frame.shape
    img_rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
    results = hands_detector.process(img_rgb)

    hands_data = []
    current_action = ""
    hand_pose = "none"
    now = time.time()

    if results.multi_hand_landmarks:
        hand_landmarks = results.multi_hand_landmarks[0]
        handedness_label = "Right"
        if results.multi_handedness:
            handedness_label = results.multi_handedness[0].classification[0].label

        lm = hand_landmarks.landmark
        wrist = lm[0]
        thumb_mcp, thumb_ip, thumb_tip = lm[2], lm[3], lm[4]
        index_mcp, index_pip, index_tip = lm[5], lm[6], lm[8]
        middle_mcp, middle_pip, middle_tip = lm[9], lm[10], lm[12]
        ring_mcp, ring_pip, ring_tip = lm[13], lm[14], lm[16]
        pinky_mcp, pinky_pip, pinky_tip = lm[17], lm[18], lm[20]

        mp_draw.draw_landmarks(frame, hand_landmarks, mp_hands.HAND_CONNECTIONS)
        ix, iy = int(index_tip.x * w), int(index_tip.y * h)
        mx, my = int(middle_tip.x * w), int(middle_tip.y * h)
        cx, cy = int(middle_mcp.x * w), int(middle_mcp.y * h)

        # ==================================================================
        # NHÁNH 1: CHẾ ĐỘ HALL OF ARMOR (LAB & LAB_ZOOMED)
        # ==================================================================
        if current_mode in ("LAB", "LAB_ZOOMED"):
            is_zoomed_mode = (current_mode == "LAB_ZOOMED")
            hand_size = max(dist_2d(middle_mcp, wrist), 0.001)

            index_ext  = dist_2d(index_tip, wrist) > dist_2d(index_pip, wrist) * 1.08
            index_fold = dist_2d(index_tip, wrist) < dist_2d(index_pip, wrist) * 1.02
            middle_ext = dist_2d(middle_tip, wrist) > dist_2d(middle_pip, wrist) * 1.06
            ring_ext   = dist_2d(ring_tip, wrist) > dist_2d(ring_pip, wrist) * 1.06
            pinky_ext  = dist_2d(pinky_tip, wrist) > dist_2d(pinky_pip, wrist) * 1.06
            thumb_ext  = dist_2d(thumb_tip, pinky_mcp) > dist_2d(thumb_mcp, pinky_mcp) * 1.15

            extended_count = sum([index_ext, middle_ext, ring_ext, pinky_ext])
            other_three_folded = (not middle_ext and not ring_ext and not pinky_ext)

            # 1. Pinch ngón cái + trỏ -> Click nút 3D DEEPWORK
            pinch_ratio = dist_2d(thumb_tip, index_tip) / hand_size
            is_pinching = (pinch_ratio < 0.28)
            is_near_pinch = (pinch_ratio < 0.42)

            is_click = False
            if is_pinching:
                if not pinch_latch:
                    is_click = True
                    pinch_latch = True
            else:
                pinch_latch = False

            # 2. Air Tap 1 ngón trỏ -> Đổi Mark tiếp theo (chỉ khi chưa Zoom)
            if not is_zoomed_mode and other_three_folded and not is_near_pinch:
                if lab_index_tap_state == "IDLE":
                    if index_ext:
                        lab_index_tap_state = "ARMED"
                elif lab_index_tap_state == "ARMED":
                    if index_fold:
                        lab_index_tap_state = "DOWN"
                        lab_index_down_time = now
                elif lab_index_tap_state == "DOWN":
                    if now - lab_index_down_time > TAP_MAX_DURATION:
                        lab_index_tap_state = "IDLE"
                    elif index_ext:
                        current_action = "next_mark"
                        lab_index_tap_state = "ARMED"
            else:
                lab_index_tap_state = "IDLE"

            # 3. Bung 5 ngón (Zoom In + Xoay 360 trái/phải) & Nắm tay (1.0x)
            spread_span = (
                dist_2d(thumb_tip, index_tip) +
                dist_2d(index_tip, middle_tip) +
                dist_2d(middle_tip, ring_tip) +
                dist_2d(ring_tip, pinky_tip)
            ) / hand_size

            is_fist = (extended_count == 0 and not is_near_pinch and lab_index_tap_state != "DOWN")
            is_spread = (extended_count == 4 and thumb_ext and spread_span > 1.22 and not is_pinching)

            if is_fist:
                hand_pose = "fist"
            elif is_spread:
                hand_pose = "spread"

            # Khi bung 5 ngón: bám theo tâm lòng bàn tay (middle_mcp) để xoay 360 cực êm
            if is_spread:
                track_x, track_y = middle_mcp.x, middle_mcp.y
            elif is_near_pinch:
                track_x = (thumb_tip.x + index_tip.x) * 0.5
                track_y = (thumb_tip.y + index_tip.y) * 0.5
            else:
                track_x, track_y = index_tip.x, index_tip.y

            smooth_x = ALPHA_LAB * track_x + (1 - ALPHA_LAB) * smooth_x
            smooth_y = ALPHA_LAB * track_y + (1 - ALPHA_LAB) * smooth_y

            hands_data.append({
                "x": round(smooth_x, 4),
                "y": round(smooth_y, 4),
                "is_drag": is_pinching,
                "is_click": is_click
            })

            mode_title = "[MODE: HALL OF ARMOR - ZOOMED 360]" if is_zoomed_mode else "[MODE: HALL OF ARMOR 3D]"
            cv2.putText(frame, mode_title, (30, 38), cv2.FONT_HERSHEY_SIMPLEX, 0.75, (0, 220, 255), 2)
            if is_pinching:
                cv2.circle(frame, (ix, iy), 14, (255, 0, 255), cv2.FILLED)
                cv2.putText(frame, "PINCH: SELECT 3D BUTTON", (30, 75), cv2.FONT_HERSHEY_SIMPLEX, 0.8, (255, 0, 255), 2)
            elif is_spread:
                cv2.circle(frame, (cx, cy), 14, (0, 255, 140), cv2.FILLED)
                if is_zoomed_mode:
                    cv2.putText(frame, "5 FINGERS: MOVE LEFT/RIGHT TO ROTATE 360", (30, 75), cv2.FONT_HERSHEY_SIMPLEX, 0.75, (0, 255, 140), 2)
                else:
                    cv2.putText(frame, "5 FINGERS OPEN: ZOOM IN", (30, 75), cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 255, 0), 2)
            elif is_fist:
                cv2.putText(frame, "FIST: NORMAL SIZE (1.0x)", (30, 75), cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 165, 255), 2)
            elif lab_index_tap_state == "ARMED":
                cv2.putText(frame, "1 INDEX: TAP TO NEXT MARK", (30, 75), cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 255, 255), 2)

        # ==================================================================
        # NHÁNH 2: CHẾ ĐỘ DEEP WORK
        # ==================================================================
        else:
            hand_size = max(dist_3d(middle_mcp, wrist), 0.001)
            hand_size_2d = max(dist_2d(middle_mcp, wrist), 0.001)

            smooth_x = ALPHA_DW * index_tip.x + (1 - ALPHA_DW) * smooth_x
            smooth_y = ALPHA_DW * index_tip.y + (1 - ALPHA_DW) * smooth_y

            thumb_extended  = dist_3d(thumb_tip, wrist) > dist_3d(thumb_ip, wrist)
            index_extended  = dist_3d(index_tip, wrist) > dist_3d(index_pip, wrist) * 1.05
            middle_extended = dist_3d(middle_tip, wrist) > dist_3d(middle_pip, wrist) * 1.05
            ring_extended   = dist_3d(ring_tip, wrist) > dist_3d(ring_pip, wrist) * 1.05
            pinky_extended  = dist_3d(pinky_tip, wrist) > dist_3d(pinky_pip, wrist) * 1.05

            ring_folded  = dist_3d(ring_tip, wrist) < dist_3d(ring_mcp, wrist) * 1.25
            pinky_folded = dist_3d(pinky_tip, wrist) < dist_3d(pinky_mcp, wrist) * 1.25

            idx_mid_dist = dist_3d(index_tip, middle_tip) / hand_size
            idx_pinky_dist = dist_3d(index_tip, pinky_tip) / hand_size

            spread_span_2d = (
                dist_2d(thumb_tip, index_tip) +
                dist_2d(index_tip, middle_tip) +
                dist_2d(middle_tip, ring_tip) +
                dist_2d(ring_tip, pinky_tip)
            ) / hand_size_2d
            palm_width = dist_2d(index_mcp, pinky_mcp) / hand_size_2d
            if handedness_label == "Right":
                palm_facing_cam = (thumb_tip.x < pinky_mcp.x) and (palm_width > 0.42)
            else:
                palm_facing_cam = (thumb_tip.x > pinky_mcp.x) and (palm_width > 0.42)

            is_wide_open_palm = (
                thumb_extended and index_extended and middle_extended and ring_extended and pinky_extended
                and spread_span_2d > 1.28 and palm_facing_cam
            )

            is_click = False
            exiting_to_lab = False

            if is_wide_open_palm and now > palm_cooldown_until:
                if not palm_up_tracking:
                    palm_up_tracking = True
                    palm_start_y = middle_mcp.y
                else:
                    if (palm_start_y - middle_mcp.y) > PALM_SWIPE_UP_THRESHOLD:
                        current_action = "palm_swipe_up"
                        palm_up_tracking = False
                        palm_cooldown_until = now + 1.5
                        exiting_to_lab = True
                        is_dragging = False
                        is_swiping = False
                        print("--- PALM SWIPE UP: QUAY VỀ HALL OF ARMOR ---")
                    elif middle_mcp.y > palm_start_y + 0.04:
                        palm_start_y = middle_mcp.y
            else:
                palm_up_tracking = False

            if not exiting_to_lab:
                is_flat_hand = (thumb_extended and index_extended and middle_extended
                                and ring_extended and pinky_extended)
                is_fingers_closed = idx_pinky_dist < 0.85

                if now > swipe_cooldown_until:
                    if is_flat_hand and is_fingers_closed:
                        if not is_swiping:
                            is_swiping = True
                            swipe_start_x = wrist.x
                            swipe_start_time = now
                        else:
                            if now - swipe_start_time > 1.2:
                                swipe_start_x = wrist.x
                                swipe_start_time = now
                            elif (swipe_start_x - wrist.x) > SWIPE_THRESHOLD:
                                current_action = "swipe_left"
                                swipe_cooldown_until = now + 1.5
                                is_swiping = False
                                print("--- VUỐT TRÁI: CHUYỂN BACKGROUND ---")
                    else:
                        is_swiping = False

                raw_drag_condition = (
                    index_extended and middle_extended and
                    ring_folded and pinky_folded and
                    (idx_mid_dist < 0.28)
                )

                if raw_drag_condition:
                    is_dragging = True
                    drag_off_frames = 0
                else:
                    if is_dragging:
                        drag_off_frames += 1
                        if drag_off_frames >= MAX_DRAG_OFF_FRAMES:
                            is_dragging = False
                            drag_off_frames = 0

                index_flex_ratio = dist_3d(index_tip, index_mcp) / hand_size

                if not is_dragging and not is_swiping and not is_wide_open_palm:
                    if tap_state == "UP":
                        if index_flex_ratio < 0.58:
                            tap_state = "DOWN"
                            tap_start_time = now
                    elif tap_state == "DOWN":
                        if index_flex_ratio > 0.68:
                            duration = now - tap_start_time
                            if 0.06 <= duration <= 0.38:
                                is_click = True
                            tap_state = "UP"
                        elif now - tap_start_time > 0.45:
                            tap_state = "UP"
                else:
                    tap_state = "UP"

            hands_data.append({
                "x": round(smooth_x, 4),
                "y": round(smooth_y, 4),
                "is_drag": is_dragging,
                "is_click": is_click
            })

            cv2.putText(frame, "[MODE: DEEP WORK 2D]", (30, 38), cv2.FONT_HERSHEY_SIMPLEX, 0.75, (0, 255, 160), 2)
            if current_action == "palm_swipe_up":
                cv2.putText(frame, "PALM SWIPE UP -> LAB 3D!", (30, 75), cv2.FONT_HERSHEY_SIMPLEX, 0.85, (0, 255, 255), 2)
            elif is_wide_open_palm:
                cv2.putText(frame, "OPEN PALM: SWIPE UP TO EXIT", (30, 75), cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 255, 180), 2)
            elif is_swiping:
                cv2.putText(frame, "SWIPING LEFT (BG)...", (30, 75), cv2.FONT_HERSHEY_SIMPLEX, 0.85, (0, 255, 0), 2)
            elif is_dragging:
                cv2.line(frame, (ix, iy), (mx, my), (0, 255, 255), 3)
                cv2.circle(frame, (ix, iy), 10, (0, 255, 255), cv2.FILLED)
            elif is_click:
                cv2.circle(frame, (ix, iy), 16, (255, 0, 255), cv2.FILLED)
            else:
                cv2.circle(frame, (ix, iy), 8, (0, 0, 255), cv2.FILLED)
    else:
        tap_state = "UP"
        is_swiping = False
        pinch_latch = False
        lab_index_tap_state = "IDLE"
        palm_up_tracking = False
        if is_dragging:
            drag_off_frames += 1
            if drag_off_frames >= MAX_DRAG_OFF_FRAMES:
                is_dragging = False
                drag_off_frames = 0

    payload = {
        "action": current_action,
        "pose": hand_pose,
        "hands": hands_data
    }

    sock_send.sendto(json.dumps(payload).encode('utf-8'), (UDP_IP, SEND_PORT))
    cv2.imshow(WINDOW_NAME, frame)
    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

cap.release()
cv2.destroyAllWindows()
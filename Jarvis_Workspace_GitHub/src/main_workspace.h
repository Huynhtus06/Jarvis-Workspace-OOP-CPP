#ifndef MAIN_WORKSPACE_H
#define MAIN_WORKSPACE_H

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/packet_peer_udp.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/video_stream_player.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/texture_progress_bar.hpp>
#include <godot_cpp/classes/rich_text_label.hpp>
#include <godot_cpp/classes/scroll_container.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <godot_cpp/classes/audio_stream_player.hpp>
#include <godot_cpp/classes/audio_stream_wav.hpp>
#include <godot_cpp/classes/audio_effect_spectrum_analyzer_instance.hpp>
#include <godot_cpp/classes/slider.hpp>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/classes/label3d.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/classes/video_stream.hpp>

#include <vector>
#include <functional>

namespace godot {

class MainWorkspaceCpp : public Node3D {
    GDCLASS(MainWorkspaceCpp, Node3D)

public:
    enum HubState {
        HALL_OF_ARMOR = 0,
        GRANTED_WAIT = 1,
        REACTOR_SEQUENCE = 2,
        DEEP_WORK = 3
    };

private:
    Ref<PacketPeerUDP> server;
    Ref<PacketPeerUDP> udp_sender;
    int port = 5005;
    int python_control_port = 5006;

    // --- REFERENCES DEEP WORK UI ---
    Control *hand_cursor_2d = nullptr;
    VideoStreamPlayer *video_stream_player = nullptr;

    Label *timer_label = nullptr;
    Label *status_label = nullptr;
    TextureProgressBar *timer_ring = nullptr;
    TextureProgressBar *timer_ring_glow = nullptr;

    Control *pomo_btn = nullptr;
    Control *short_break_btn = nullptr;
    Control *long_break_btn = nullptr;
    Control *start_btn = nullptr;
    Control *reset_btn = nullptr;

    // --- CUSTOM TIME UI ---
    Control *settings_btn = nullptr;
    Control *custom_time_panel = nullptr;
    Control *ok_btn = nullptr;

    RichTextLabel *hour_tumbler = nullptr;
    RichTextLabel *min_tumbler = nullptr;
    RichTextLabel *sec_tumbler = nullptr;

    // --- MUSIC SOUNDSCAPES UI ---
    Control *music_btn = nullptr;
    Control *music_panel = nullptr;
    ScrollContainer *track_scroll = nullptr;
    VBoxContainer *track_container = nullptr;
    AudioStreamPlayer *audio_player = nullptr;
    Slider *volume_slider = nullptr;

    // --- HỆ THỐNG ÂM THANH HALL OF ARMOR & AUDIO DUCKING ---
    AudioStreamPlayer *hub_bgm_player = nullptr;
    AudioStreamPlayer *granted_player = nullptr;
    std::vector<AudioStreamPlayer *> sfx_pool;
    int sfx_pool_idx = 0;
    Dictionary sfx_streams;

    // --- ÂM THANH UI TỔNG HỢP ---
    std::vector<AudioStreamPlayer *> ui_sfx_pool;
    int ui_sfx_idx = 0;
    Ref<AudioStreamWAV> ui_hover_wav;
    Ref<AudioStreamWAV> ui_tick_wav;
    Ref<AudioStreamWAV> ui_click_wav;
    Ref<AudioStreamWAV> ui_alarm_beep_wav;
    Dictionary hovered_buttons_state;

    const double HUB_BGM_NORMAL_DB = -9.0;
    const double HUB_BGM_DUCKED_DB = -26.0;

    // --- HUB 3D & HALL OF ARMOR REFERENCES ---
    HubState hub_state = HALL_OF_ARMOR;
    double granted_wait_timer = 0.0;

    Node3D *hub_3d = nullptr;
    Node3D *camera_pivot = nullptr;
    Camera3D *camera_3d = nullptr;
    Node3D *armor_carousel = nullptr;
    Node3D *arc_reactor = nullptr;
    CanvasLayer *ui_hub_3d = nullptr;
    CanvasLayer *ui_deep_work = nullptr;

    std::vector<Node3D *> armor_anchors;
    std::vector<Vector3> armor_slot_positions;
    std::vector<Vector3> base_armor_scales;
    Vector3 podium_pos = Vector3(0.0f, 0.22f, 0.0f);
    int current_armor_idx = 0;
    double target_zoom_mult = 1.0;
    double current_zoom_mult = 1.0;
    const double MAX_ZOOM_MULT = 2.05;

    // --- XOAY 360 ĐỘ ---
    double target_armor_yaw = 0.0;
    double current_armor_yaw = 0.0;
    bool has_active_hand = false;
    double raw_hand_norm_x = 0.5;
    bool prev_spread_active = false;
    Node3D *podium_turntable_ring = nullptr;
    Ref<StandardMaterial3D> podium_turntable_mat;

    // --- 3D HOLOGRAM BUTTON & LOCK SYSTEM ---
    Node3D *holo_btn_root = nullptr;
    Ref<StandardMaterial3D> holo_btn_panel_mat;
    Ref<StandardMaterial3D> holo_btn_border_mat;
    Label3D *holo_btn_label = nullptr;
    Node3D *holo_lock_group = nullptr;
    double holo_btn_hover_scale = 1.0;
    double holo_shake_timer = 0.0;
    double reactor_seq_timer = 0.0;

    struct ReactorPartBase {
        Node3D *node;
        Vector3 pos;
        Vector3 scale;
    };
    std::vector<ReactorPartBase> reactor_part_bases;
    Node3D *lab_stage_node = nullptr;
    double mode_sync_timer = 0.0;

    // --- WORKSHOP PROPS ---
    Node3D *imported_robot_anchor = nullptr;
    double robot_base_rot_y = 0.55;
    double robot_nod_timer = 0.0;
    Node3D *holo_globe_node = nullptr;
    Node3D *holo_globe_ring = nullptr;
    Node3D *holo_arc_core_node = nullptr;
    std::vector<MeshInstance3D *> holo_chart_bars;
    std::vector<MeshInstance3D *> holo_hex_nodes;
    Node3D *switch_vfx_root = nullptr;
    std::vector<MeshInstance3D *> switch_vfx_rings;
    double switch_vfx_timer = 0.0;

    struct DustParticle {
        MeshInstance3D *node;
        Vector3 base;
        double speed;
        double phase;
    };
    std::vector<DustParticle> white_dust_particles;
    double workshop_anim_time = 0.0;

    // --- AUDIO & TRACKS ---
    Array track_streams;
    struct TrackCardData {
        Control *card;
        Control *play_btn;
        Label *overlay;
        Label *wave;
        Ref<AudioStream> stream;
    };
    std::vector<TrackCardData> card_data_list;
    int current_playing_index = -1;

    Ref<AudioEffectSpectrumAnalyzerInstance> spectrum_analyzer;
    double wave_timer = 0.0;

    int custom_h = 0;
    int custom_m = 0;
    int custom_s = 0;

    PackedStringArray background_paths;
    int current_bg_index = 0;
    bool is_switching_bg = false;

    Vector2 target_screen_pos = Vector2();
    Vector2 current_cursor_pos = Vector2();
    Vector2 last_cursor_pos = Vector2();
    double smoothing_speed = 25.0;
    bool prev_is_click = false;
    double click_radius_pixels = 80.0;

    double total_time = 25.0 * 60.0;
    double time_left = 25.0 * 60.0;
    bool is_timer_running = false;
    String current_mode = "pomo";

protected:
    static void _bind_methods();

public:
    MainWorkspaceCpp();
    ~MainWorkspaceCpp();

    void _ready() override;
    void _process(double delta) override;

private:
    void _setup_procedural_ui_sfx();
    Ref<AudioStreamWAV> _generate_synth_wav(double duration, double freq_start, double freq_end, double amp, bool is_mechanical_tick);
    void _play_ui_sfx(const Ref<AudioStreamWAV> &wav, double pitch_min = 0.97, double pitch_max = 1.03, double vol_db = -4.0);
    void _play_times_up_triple_beep();

    void _cleanup_extra_ring_if_any();
    Ref<StyleBoxFlat> _create_neon_purple_button_style(bool is_hovered = false);
    void _style_control_with_purple_border(Control *ctrl, bool is_hovered = false);
    void _force_icon_pure_white(Control *btn);
    void _apply_deepwork_visual_polish();
    void _fix_deepwork_center_alignment();
    void _update_timer_ring_color();

    void _sync_mode_to_python();
    void _ensure_global_cursor_layer();
    bool _is_one_finger_pointing(const String &hand_pose) const;

    void _setup_imported_robot_arm();
    void _process_workshop_animations(double delta);
    void _build_procedural_hall_of_armor();
    void _build_3d_hologram_button();
    bool _is_armor_unlocked(int idx) const;
    void _update_holo_button_for_armor(int idx);
    void _init_hub_3d();
    void _auto_fit_legacy_mark(Node3D *model, double target_height);
    void _hide_artifact_line_surfaces(Node3D *model);
    void _normalize_new_model_pivot_based(Node3D *model, double target_height, double base_yaw_deg);
    void _refine_armor_materials(Node *node);
    void _process_hub_3d(double delta, const String &hand_action, const String &hand_pose, bool received_click);
    void _switch_podium_armor(int step);
    void _move_armor_to_podium(int idx, bool instant);

    void _begin_access_granted_sequence();
    void _process_granted_wait(double delta);
    void _cache_reactor_parts();
    void _reset_reactor_parts();
    void _start_reactor_sequence();
    void _process_reactor_sequence(double delta);
    void _enter_deep_work_2d();
    void _return_to_hall_of_armor();

    void _setup_hub_audio_system();
    double _get_sfx_base_db(const String &sfx_key) const;
    void _play_sfx(const String &sfx_key, double pitch_min = 0.98, double pitch_max = 1.02, double start_offset = 0.0, double max_duration = -1.0);
    void _set_hub_bgm_active(bool active);
    void _update_hub_audio_ducking(double delta);
    void _on_hub_bgm_finished();
    void _stop_sfx_token(AudioStreamPlayer *player, int token);

    void _process_deep_work_2d(double delta, const String &hand_action, bool received_click, bool is_drag_held);
    void _update_realtime_wave_visualizer(double delta);
    void _setup_manual_track_cards();
    void _on_track_clicked(int index);
    void _update_manual_card_styles();
    void _on_volume_changed(double value);
    void _toggle_music_panel();

    void _process_tumbler_drag(RichTextLabel *tumbler, int max_val, const String &type);
    void _update_tumbler_visual(RichTextLabel *tumbler, int current_val, int max_val);
    void _on_settings_clicked();
    void _on_ok_clicked();
    void _next_background();
    void _apply_new_bg_stream(const Ref<VideoStream> &stream);
    void _finish_bg_switch();
    void _process_button_hover_and_click(Control *btn, bool is_clicked, const std::function<void()> &click_action);
    void _animate_click_effect(Control *btn);
    void _select_mode(const String &mode);
    void _on_start_clicked();
    void _on_reset_clicked();
    void _update_timer_display();
    void _update_start_button_text(const String &txt);
    void _update_status(const String &msg);
};

} // namespace godot

#endif // MAIN_WORKSPACE_H
#include "main_workspace.h"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/json.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/audio_server.hpp>
#include <godot_cpp/classes/audio_stream_mp3.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/texture_button.hpp>
#include <godot_cpp/classes/texture_rect.hpp>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/panel.hpp>
#include <godot_cpp/classes/panel_container.hpp>
#include <godot_cpp/classes/tween.hpp>
#include <godot_cpp/classes/property_tweener.hpp>
#include <godot_cpp/classes/callback_tweener.hpp>
#include <godot_cpp/classes/interval_tweener.hpp>
#include <godot_cpp/classes/world_environment.hpp>
#include <godot_cpp/classes/environment.hpp>
#include <godot_cpp/classes/plane_mesh.hpp>
#include <godot_cpp/classes/cylinder_mesh.hpp>
#include <godot_cpp/classes/torus_mesh.hpp>
#include <godot_cpp/classes/box_mesh.hpp>
#include <godot_cpp/classes/sphere_mesh.hpp>
#include <godot_cpp/classes/omni_light3d.hpp>
#include <godot_cpp/classes/spot_light3d.hpp>
#include <godot_cpp/classes/random_number_generator.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/engine.hpp>

using namespace godot;

MainWorkspaceCpp::MainWorkspaceCpp() {
    server.instantiate();
    udp_sender.instantiate();

    background_paths.push_back("res://assets/videos/background 1 (1).ogv");
    background_paths.push_back("res://assets/videos/background2.ogv");
    background_paths.push_back("res://assets/videos/background3.ogv");
    background_paths.push_back("res://assets/videos/waterful.ogv");
    background_paths.push_back("res://assets/videos/forest.ogv");
    background_paths.push_back("res://assets/videos/lake.ogv");
    background_paths.push_back("res://assets/videos/library.ogv");
    background_paths.push_back("res://assets/videos/ocean.ogv");
    background_paths.push_back("res://assets/videos/river.ogv");
    background_paths.push_back("res://assets/videos/sea.ogv");
}

MainWorkspaceCpp::~MainWorkspaceCpp() {
    if (server.is_valid()) {
        server->close();
    }
    if (udp_sender.is_valid()) {
        udp_sender->close();
    }
}

void MainWorkspaceCpp::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_volume_changed", "value"), &MainWorkspaceCpp::_on_volume_changed);
    ClassDB::bind_method(D_METHOD("_on_track_clicked", "index"), &MainWorkspaceCpp::_on_track_clicked);
    ClassDB::bind_method(D_METHOD("_on_hub_bgm_finished"), &MainWorkspaceCpp::_on_hub_bgm_finished);
    ClassDB::bind_method(D_METHOD("_stop_sfx_token", "player", "token"), &MainWorkspaceCpp::_stop_sfx_token);
    ClassDB::bind_method(D_METHOD("_apply_new_bg_stream", "stream"), &MainWorkspaceCpp::_apply_new_bg_stream);
    ClassDB::bind_method(D_METHOD("_finish_bg_switch"), &MainWorkspaceCpp::_finish_bg_switch);
    ClassDB::bind_method(D_METHOD("_fix_deepwork_center_alignment"), &MainWorkspaceCpp::_fix_deepwork_center_alignment);
    ClassDB::bind_method(D_METHOD("_play_ui_sfx", "wav", "pitch_min", "pitch_max", "vol_db"), &MainWorkspaceCpp::_play_ui_sfx);
}

void MainWorkspaceCpp::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) return;
    hand_cursor_2d = Object::cast_to<Control>(find_child("HandCursor2D", true, false));
    video_stream_player = Object::cast_to<VideoStreamPlayer>(get_node_or_null("UI/VideoStreamPlayer"));

    timer_label = Object::cast_to<Label>(get_node_or_null("UI/TimerLabel"));
    status_label = Object::cast_to<Label>(get_node_or_null("UI/StatusLabel"));
    timer_ring = Object::cast_to<TextureProgressBar>(get_node_or_null("UI/TimerRing"));
    timer_ring_glow = Object::cast_to<TextureProgressBar>(get_node_or_null("UI/TimerRingGlow"));

    pomo_btn = Object::cast_to<Control>(get_node_or_null("UI/ModeContainer/PomoBtn"));
    short_break_btn = Object::cast_to<Control>(get_node_or_null("UI/ModeContainer/ShortBreakBtn"));
    long_break_btn = Object::cast_to<Control>(get_node_or_null("UI/ModeContainer/LongBreakBtn"));
    start_btn = Object::cast_to<Control>(get_node_or_null("UI/ControlContainer/StartBtn"));
    reset_btn = Object::cast_to<Control>(get_node_or_null("UI/ControlContainer/ResetBtn"));

    settings_btn = Object::cast_to<Control>(get_node_or_null("UI/SettingsBtn"));
    custom_time_panel = Object::cast_to<Control>(get_node_or_null("UI/CustomTimePanel"));
    ok_btn = Object::cast_to<Control>(get_node_or_null("UI/CustomTimePanel/OkBtn"));

    hour_tumbler = Object::cast_to<RichTextLabel>(get_node_or_null("UI/CustomTimePanel/HourTumbler"));
    min_tumbler = Object::cast_to<RichTextLabel>(get_node_or_null("UI/CustomTimePanel/MinuteTumbler"));
    sec_tumbler = Object::cast_to<RichTextLabel>(get_node_or_null("UI/CustomTimePanel/SecondTumbler"));

    music_btn = Object::cast_to<Control>(get_node_or_null("UI/MusicBtn"));
    music_panel = Object::cast_to<Control>(get_node_or_null("UI/MusicPanel"));
    track_scroll = Object::cast_to<ScrollContainer>(get_node_or_null("UI/MusicPanel/VBoxContainer/TrackScroll"));
    track_container = Object::cast_to<VBoxContainer>(get_node_or_null("UI/MusicPanel/VBoxContainer/TrackScroll/TrackContainer"));
    audio_player = Object::cast_to<AudioStreamPlayer>(get_node_or_null("UI/MusicPanel/VBoxContainer/AudioStreamPlayer"));
    volume_slider = Object::cast_to<Slider>(get_node_or_null("UI/MusicPanel/VBoxContainer/VolumeContainer/VolumeSlider"));

    hub_3d = Object::cast_to<Node3D>(get_node_or_null("Hub3D"));
    camera_pivot = Object::cast_to<Node3D>(get_node_or_null("Hub3D/CameraPivot"));
    camera_3d = Object::cast_to<Camera3D>(get_node_or_null("Hub3D/CameraPivot/Camera3D"));
    armor_carousel = Object::cast_to<Node3D>(get_node_or_null("Hub3D/ArmorCarousel"));
    arc_reactor = Object::cast_to<Node3D>(get_node_or_null("Hub3D/ArcReactorCore"));
    ui_hub_3d = Object::cast_to<CanvasLayer>(get_node_or_null("UI_Hub3D"));
    ui_deep_work = Object::cast_to<CanvasLayer>(get_node_or_null("UI"));

    ResourceLoader *rl = ResourceLoader::get_singleton();
    const char *audio_files[10] = {
        "res://assets/audio/white_noise_1.mp3",
        "res://assets/audio/white_noise_2.mp3",
        "res://assets/audio/thunderstorm.mp3",
        "res://assets/audio/alpha_waves.mp3",
        "res://assets/audio/beta_waves.mp3",
        "res://assets/audio/ambient_chillout.mp3",
        "res://assets/audio/piano.mp3",
        "res://assets/audio/classical.mp3",
        "res://assets/audio/dramatic_classical.mp3",
        "res://assets/audio/lofi_chill.mp3"
    };
    track_streams.clear();
    for (int i = 0; i < 10; i++) {
        if (rl->exists(audio_files[i])) {
            track_streams.append(rl->load(audio_files[i]));
        } else {
            track_streams.append(Variant());
        }
    }

    server->bind(port, "127.0.0.1");
    udp_sender->set_dest_address("127.0.0.1", python_control_port);

    _ensure_global_cursor_layer();
    _setup_procedural_ui_sfx();
    _cleanup_extra_ring_if_any();
    _apply_deepwork_visual_polish();
    _select_mode("pomo");

    _update_tumbler_visual(hour_tumbler, custom_h, 23);
    _update_tumbler_visual(min_tumbler, custom_m, 59);
    _update_tumbler_visual(sec_tumbler, custom_s, 59);

    AudioServer *as = AudioServer::get_singleton();
    if (as != nullptr && as->get_bus_effect_count(0) > 0) {
        spectrum_analyzer = as->get_bus_effect_instance(0, 0);
    }

    if (volume_slider != nullptr) {
        volume_slider->set_value(0.8);
        _on_volume_changed(0.8);
        Callable vol_cb = Callable(this, "_on_volume_changed");
        if (!volume_slider->is_connected("value_changed", vol_cb)) {
            volume_slider->connect("value_changed", vol_cb);
        }
    }

    _setup_manual_track_cards();

    if (music_panel != nullptr) {
        music_panel->set_visible(false);
    }

    _setup_hub_audio_system();
    _cache_reactor_parts();
    _build_procedural_hall_of_armor();
    _setup_imported_robot_arm();
    _build_3d_hologram_button();
    _init_hub_3d();
}

void MainWorkspaceCpp::_cleanup_extra_ring_if_any() {
    if (timer_ring == nullptr) return;
    Node *extra = timer_ring->get_node_or_null("InnerThickProgressRing");
    if (extra != nullptr) {
        extra->queue_free();
    }
}

void MainWorkspaceCpp::_setup_procedural_ui_sfx() {
    for (int i = 0; i < 6; i++) {
        AudioStreamPlayer *p = memnew(AudioStreamPlayer);
        p->set_name(vformat("DeepWorkUISFX_%d", i));
        add_child(p);
        ui_sfx_pool.push_back(p);
    }

    ui_hover_wav = _generate_synth_wav(0.055, 920.0, 1380.0, 0.24, false);
    ui_tick_wav = _generate_synth_wav(0.024, 2100.0, 680.0, 0.42, true);
    ui_click_wav = _generate_synth_wav(0.075, 1150.0, 1720.0, 0.32, false);
    ui_alarm_beep_wav = _generate_synth_wav(0.13, 1560.0, 1480.0, 0.55, false);
}

Ref<AudioStreamWAV> MainWorkspaceCpp::_generate_synth_wav(double duration, double freq_start, double freq_end, double amp, bool is_mechanical_tick) {
    int mix_rate = 22050;
    int sample_count = (int)(duration * mix_rate);
    PackedByteArray data;
    data.resize(sample_count * 2);
    double phase = 0.0;

    for (int i = 0; i < sample_count; i++) {
        double t = (double)i / (double)Math::max(sample_count, 1);
        double freq = Math::lerp(freq_start, freq_end, t);
        phase += (Math_TAU * freq) / (double)mix_rate;
        double env = Math::pow(1.0 - t, is_mechanical_tick ? 2.4 : 1.4);
        double wave = Math::sin(phase);
        if (is_mechanical_tick) {
            double s_val = Math::sin(phase * 1.8);
            double sgn = (s_val > 0.0) ? 1.0 : ((s_val < 0.0) ? -1.0 : 0.0);
            wave = wave * 0.65 + sgn * 0.35;
        }
        int s = (int)(Math::clamp(wave * env * amp, -1.0, 1.0) * 32767.0);
        data.set(i * 2, s & 0xFF);
        data.set(i * 2 + 1, (s >> 8) & 0xFF);
    }

    Ref<AudioStreamWAV> wav;
    wav.instantiate();
    wav->set_format(AudioStreamWAV::FORMAT_16_BITS);
    wav->set_mix_rate(mix_rate);
    wav->set_stereo(false);
    wav->set_data(data);
    return wav;
}

void MainWorkspaceCpp::_play_ui_sfx(const Ref<AudioStreamWAV> &wav, double pitch_min, double pitch_max, double vol_db) {
    if (wav.is_null() || ui_sfx_pool.empty()) return;
    AudioStreamPlayer *p = ui_sfx_pool[ui_sfx_idx];
    ui_sfx_idx = (ui_sfx_idx + 1) % (int)ui_sfx_pool.size();
    p->stop();
    p->set_stream(wav);
    p->set_pitch_scale(UtilityFunctions::randf() * (pitch_max - pitch_min) + pitch_min);
    p->set_volume_db(vol_db);
    p->play();
}

void MainWorkspaceCpp::_play_times_up_triple_beep() {
    Ref<Tween> tw = create_tween();
    tw->tween_callback(Callable(this, "_play_ui_sfx").bind(ui_alarm_beep_wav, 1.0, 1.0, 2.0));
    tw->tween_interval(0.20);
    tw->tween_callback(Callable(this, "_play_ui_sfx").bind(ui_alarm_beep_wav, 1.0, 1.0, 2.0));
    tw->tween_interval(0.20);
    tw->tween_callback(Callable(this, "_play_ui_sfx").bind(ui_alarm_beep_wav, 1.08, 1.08, 2.5));
}

Ref<StyleBoxFlat> MainWorkspaceCpp::_create_neon_purple_button_style(bool is_hovered) {
    Ref<StyleBoxFlat> sb;
    sb.instantiate();
    sb->set_bg_color(is_hovered ? Color(0.16f, 0.06f, 0.28f, 0.88f) : Color(0.09f, 0.03f, 0.17f, 0.78f));
    sb->set_border_color(is_hovered ? Color(0.84f, 0.35f, 1.0f, 1.0f) : Color(0.68f, 0.18f, 0.96f, 0.95f));
    sb->set_border_width_all(2);
    sb->set_corner_radius_all(12);
    sb->set_shadow_color(Color(0.68f, 0.16f, 0.98f, is_hovered ? 0.45f : 0.25f));
    sb->set_shadow_size(is_hovered ? 8 : 4);
    return sb;
}

void MainWorkspaceCpp::_style_control_with_purple_border(Control *ctrl, bool is_hovered) {
    if (ctrl == nullptr) return;
    Ref<StyleBoxFlat> sb = _create_neon_purple_button_style(is_hovered);
    if (Object::cast_to<Button>(ctrl)) {
        ctrl->add_theme_stylebox_override("normal", sb);
        ctrl->add_theme_stylebox_override("hover", _create_neon_purple_button_style(true));
        ctrl->add_theme_stylebox_override("pressed", _create_neon_purple_button_style(true));
        ctrl->add_theme_stylebox_override("focus", sb);
    } else if (Object::cast_to<Panel>(ctrl) || Object::cast_to<PanelContainer>(ctrl)) {
        ctrl->add_theme_stylebox_override("panel", sb);
    } else {
        Panel *border_bg = Object::cast_to<Panel>(ctrl->get_node_or_null("AutoPurpleBorder"));
        if (border_bg == nullptr) {
            border_bg = memnew(Panel);
            border_bg->set_name("AutoPurpleBorder");
            border_bg->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
            border_bg->set_anchors_preset(Control::PRESET_FULL_RECT);
            border_bg->set_draw_behind_parent(true);
            ctrl->add_child(border_bg);
            ctrl->move_child(border_bg, 0);
        }
        border_bg->add_theme_stylebox_override("panel", sb);
    }
}

void MainWorkspaceCpp::_force_icon_pure_white(Control *btn) {
    if (btn == nullptr) return;
    Ref<Shader> sh;
    sh.instantiate();
    sh->set_code(
        "shader_type canvas_item;\n"
        "void fragment() {\n"
        "\tvec4 tex = texture(TEXTURE, UV);\n"
        "\tCOLOR = vec4(1.0, 1.0, 1.0, tex.a * COLOR.a);\n"
        "}\n"
    );
    Ref<ShaderMaterial> mat;
    mat.instantiate();
    mat->set_shader(sh);

    if (Object::cast_to<TextureButton>(btn) || Object::cast_to<TextureRect>(btn)) {
        btn->set_material(mat);
    }
    TypedArray<Node> children = btn->get_children();
    for (int i = 0; i < children.size(); i++) {
        Node *child = Object::cast_to<Node>(children[i]);
        if (child == nullptr || child->get_name() == StringName("AutoPurpleBorder")) continue;
        CanvasItem *ci = Object::cast_to<CanvasItem>(child);
        if (ci != nullptr) {
            ci->set_material(mat);
            ci->set_modulate(Color(1, 1, 1, 1));
            ci->set_self_modulate(Color(1, 1, 1, 1));
        }
    }
}

void MainWorkspaceCpp::_apply_deepwork_visual_polish() {
    _style_control_with_purple_border(music_btn, false);
    _style_control_with_purple_border(settings_btn, false);
    _force_icon_pure_white(settings_btn);

    Control *btns[8] = { pomo_btn, short_break_btn, long_break_btn, start_btn, reset_btn, music_btn, settings_btn, ok_btn };
    for (int i = 0; i < 8; i++) {
        if (btns[i] != nullptr && btns[i]->get_size() != Vector2()) {
            btns[i]->set_pivot_offset(btns[i]->get_size() * 0.5f);
        }
    }

    _fix_deepwork_center_alignment();
    _update_timer_ring_color();
}

void MainWorkspaceCpp::_fix_deepwork_center_alignment() {
    if (timer_ring == nullptr) return;
    Rect2 ring_rect = timer_ring->get_global_rect();
    if (ring_rect.size.x <= 1.0f) return;

    float ring_center_x = ring_rect.position.x + ring_rect.size.x * 0.5f;

    if (timer_label != nullptr) {
        timer_label->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
        timer_label->set_vertical_alignment(VERTICAL_ALIGNMENT_CENTER);
        float lbl_w = Math::max(timer_label->get_size().x, ring_rect.size.x);
        Vector2 sz = timer_label->get_size();
        sz.x = lbl_w;
        timer_label->set_size(sz);
        Vector2 gp = timer_label->get_global_position();
        gp.x = ring_center_x - lbl_w * 0.5f;
        timer_label->set_global_position(gp);
    }

    if (status_label != nullptr) {
        status_label->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
        status_label->set_vertical_alignment(VERTICAL_ALIGNMENT_CENTER);
        float st_w = Math::max(status_label->get_size().x, ring_rect.size.x);
        Vector2 sz = status_label->get_size();
        sz.x = st_w;
        status_label->set_size(sz);
        Vector2 gp = status_label->get_global_position();
        gp.x = ring_center_x - st_w * 0.5f;
        status_label->set_global_position(gp);
    }
}

void MainWorkspaceCpp::_update_timer_ring_color() {
    if (timer_ring == nullptr) return;
    double ratio = Math::clamp(time_left / Math::max(total_time, 0.001), 0.0, 1.0);
    bool is_nearly_done = (ratio <= 0.20) || (time_left <= 10.0 && total_time > 10.0) || (time_left <= 0.0);

    Color target_color;
    if (is_nearly_done) {
        double pulse = 0.85 + 0.15 * Math::sin((double)Time::get_singleton()->get_ticks_msec() * 0.012);
        target_color = Color(1.0f, (float)(0.14 * pulse), (float)(0.22 * pulse), 1.0f);
    } else if (ratio <= 0.50) {
        target_color = Color(1.0f, 0.84f, 0.12f, 1.0f);
    } else {
        target_color = Color(0.18f, 0.95f, 0.42f, 1.0f);
    }

    timer_ring->set_modulate(Color(1, 1, 1, 1));
    timer_ring->set_self_modulate(Color(1, 1, 1, 1));
    timer_ring->set_tint_under(Color(0.0f, 0.85f, 1.0f, 0.22f));
    timer_ring->set_tint_progress(target_color);

    if (timer_ring_glow != nullptr) {
        timer_ring_glow->set_max(total_time);
        timer_ring_glow->set_value(time_left);
        timer_ring_glow->set_tint_progress(Color(target_color.r, target_color.g, target_color.b, 0.45f));
    }
}

void MainWorkspaceCpp::_sync_mode_to_python() {
    String mode_str = "LAB";
    if (hub_state == DEEP_WORK) {
        mode_str = "DEEPWORK";
    } else if (target_zoom_mult > 1.2) {
        mode_str = "LAB_ZOOMED";
    }
    if (udp_sender.is_valid()) {
        udp_sender->put_packet(mode_str.to_utf8_buffer());
    }
}

void MainWorkspaceCpp::_ensure_global_cursor_layer() {
    if (hand_cursor_2d == nullptr) return;
    CanvasLayer *cursor_layer = Object::cast_to<CanvasLayer>(get_node_or_null("CursorLayer"));
    if (cursor_layer == nullptr) {
        cursor_layer = memnew(CanvasLayer);
        cursor_layer->set_name("CursorLayer");
        cursor_layer->set_layer(100);
        add_child(cursor_layer);
    }
    if (hand_cursor_2d->get_parent() != cursor_layer) {
        hand_cursor_2d->reparent(cursor_layer);
    }
    hand_cursor_2d->set_visible(false);
    hand_cursor_2d->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
    TypedArray<Node> children = hand_cursor_2d->get_children();
    for (int i = 0; i < children.size(); i++) {
        CanvasItem *ci = Object::cast_to<CanvasItem>(children[i]);
        if (ci != nullptr) ci->set_visible(true);
    }
}

bool MainWorkspaceCpp::_is_one_finger_pointing(const String &hand_pose) const {
    if (Input::get_singleton()->is_mouse_button_pressed(MOUSE_BUTTON_LEFT)) {
        return true;
    }
    String p = hand_pose.to_lower().strip_edges();
    if (p == "point" || p == "pointer" || p == "index" || p == "one" || p == "1" || p == "1_finger" || p == "pinch") {
        return true;
    }
    if (p == "none" && has_active_hand) {
        return true;
    }
    return false;
}

void MainWorkspaceCpp::_process(double delta) {
    if (Engine::get_singleton()->is_editor_hint()) return;
    _update_hub_audio_ducking(delta);

    mode_sync_timer += delta;
    if (mode_sync_timer >= 0.25) {
        mode_sync_timer = 0.0;
        _sync_mode_to_python();
    }

    Vector2 screen_size = get_viewport()->get_visible_rect().size;
    bool received_click = false;
    bool is_click_held = false;
    bool is_drag_held = false;
    String hand_action = "";
    String hand_pose = "none";
    has_active_hand = false;

    while (server.is_valid() && server->get_available_packet_count() > 0) {
        PackedByteArray pkt = server->get_packet();
        Ref<JSON> json;
        json.instantiate();
        if (json->parse(pkt.get_string_from_utf8()) == OK) {
            Variant data_var = json->get_data();
            if (data_var.get_type() == Variant::DICTIONARY) {
                Dictionary data = data_var;
                String act = data.get("action", "");
                if (!act.is_empty()) {
                    hand_action = act;
                }
                hand_pose = String(data.get("pose", "none"));

                Array hands = data.get("hands", Array());
                if (hands.size() > 0) {
                    Dictionary h0 = hands[0];
                    has_active_hand = true;
                    raw_hand_norm_x = (double)h0.get("x", 0.5);
                    double hy = (double)h0.get("y", 0.5);
                    target_screen_pos = Vector2((float)(raw_hand_norm_x * screen_size.x), (float)(hy * screen_size.y));
                    is_click_held = (bool)h0.get("is_click", false);
                    is_drag_held = (bool)h0.get("is_drag", false);
                    if (h0.has("pose") && hand_pose == "none") {
                        hand_pose = String(h0["pose"]);
                    }
                }
            }
        }
    }

    Input *inp = Input::get_singleton();
    if (inp->is_mouse_button_pressed(MOUSE_BUTTON_LEFT)) {
        has_active_hand = true;
        target_screen_pos = get_viewport()->get_mouse_position();
        raw_hand_norm_x = target_screen_pos.x / Math::max(screen_size.x, 1.0f);
        is_click_held = true;
    }

    if (is_click_held && !prev_is_click) {
        received_click = true;
    }
    prev_is_click = is_click_held;

    bool is_spread_now = (hand_pose.to_lower() == "spread" || inp->is_mouse_button_pressed(MOUSE_BUTTON_LEFT));
    if (is_spread_now && !prev_spread_active) {
        current_cursor_pos = target_screen_pos;
        last_cursor_pos = target_screen_pos;
    }
    prev_spread_active = is_spread_now;

    last_cursor_pos = current_cursor_pos;
    current_cursor_pos = current_cursor_pos.lerp(target_screen_pos, (float)(delta * smoothing_speed));

    bool is_lab_pointing = (hub_state == HALL_OF_ARMOR && target_zoom_mult > 1.2 && has_active_hand && _is_one_finger_pointing(hand_pose));
    if (hand_cursor_2d != nullptr) {
        hand_cursor_2d->set_visible((hub_state == DEEP_WORK) || is_lab_pointing);
        if (hand_cursor_2d->is_visible()) {
            hand_cursor_2d->set_global_position(current_cursor_pos);
        }
    }

    switch (hub_state) {
        case HALL_OF_ARMOR:
            _process_hub_3d(delta, hand_action, hand_pose, received_click);
            _process_workshop_animations(delta);
            break;
        case GRANTED_WAIT:
            _process_granted_wait(delta);
            _process_workshop_animations(delta);
            break;
        case REACTOR_SEQUENCE:
            _process_reactor_sequence(delta);
            break;
        case DEEP_WORK:
            _process_deep_work_2d(delta, hand_action, received_click, is_drag_held);
            break;
    }
}

void MainWorkspaceCpp::_setup_imported_robot_arm() {
    if (hub_3d == nullptr) return;
    Node3D *robot_node = Object::cast_to<Node3D>(hub_3d->find_child("Sketchfab_Scene", true, false));
    if (robot_node == nullptr) return;

    if (imported_robot_anchor != nullptr) {
        imported_robot_anchor->queue_free();
    }

    imported_robot_anchor = memnew(Node3D);
    imported_robot_anchor->set_name("ImportedRobotAnchor");
    imported_robot_anchor->set_position(Vector3(-2.65f, 0.0f, 1.45f));
    Vector3 rot = imported_robot_anchor->get_rotation();
    rot.y = (float)robot_base_rot_y;
    imported_robot_anchor->set_rotation(rot);
    hub_3d->add_child(imported_robot_anchor);

    robot_node->reparent(imported_robot_anchor);
    robot_node->set_position(Vector3());
    robot_node->set_rotation(Vector3());
    robot_node->set_scale(Vector3(1, 1, 1));

    TypedArray<Node> meshes = robot_node->find_children("*", "MeshInstance3D", true, false);
    float min_y = INFINITY;
    float max_y = -INFINITY;
    float cx = 0.0f;
    float cz = 0.0f;
    int count = 0;

    for (int i = 0; i < meshes.size(); i++) {
        MeshInstance3D *m = Object::cast_to<MeshInstance3D>(meshes[i]);
        if (m != nullptr && m->get_mesh().is_valid()) {
            AABB aabb = m->get_global_transform().xform(m->get_aabb());
            min_y = Math::min(min_y, aabb.position.y);
            max_y = Math::max(max_y, aabb.position.y + aabb.size.y);
            cx += aabb.get_center().x;
            cz += aabb.get_center().z;
            count++;
        }
    }

    if (count > 0 && (max_y - min_y) > 0.001f) {
        float s = 1.65f / (max_y - min_y);
        robot_node->set_scale(Vector3(s, s, s));

        float new_min_y = INFINITY;
        float new_cx = 0.0f;
        float new_cz = 0.0f;
        for (int i = 0; i < meshes.size(); i++) {
            MeshInstance3D *m = Object::cast_to<MeshInstance3D>(meshes[i]);
            if (m != nullptr && m->get_mesh().is_valid()) {
                AABB aabb = m->get_global_transform().xform(m->get_aabb());
                new_min_y = Math::min(new_min_y, aabb.position.y);
                new_cx += aabb.get_center().x;
                new_cz += aabb.get_center().z;
            }
        }
        new_cx /= (float)count;
        new_cz /= (float)count;
        Vector3 anchor_gp = imported_robot_anchor->get_global_position();
        robot_node->set_global_position(robot_node->get_global_position() + Vector3(
            anchor_gp.x - new_cx,
            anchor_gp.y - new_min_y,
            anchor_gp.z - new_cz
        ));
    }

    _refine_armor_materials(robot_node);
}

void MainWorkspaceCpp::_process_workshop_animations(double delta) {
    workshop_anim_time += delta;

    if (imported_robot_anchor != nullptr) {
        double nod_pitch = 0.0;
        double nod_yaw = 0.0;
        if (robot_nod_timer > 0.0) {
            robot_nod_timer -= delta;
            nod_pitch = Math::sin(robot_nod_timer * 18.0) * 0.08;
            nod_yaw = Math::sin(robot_nod_timer * 9.0) * 0.16;
        }
        Vector3 r_rot;
        r_rot.y = (float)(robot_base_rot_y + Math::sin(workshop_anim_time * 0.9) * 0.14 + nod_yaw);
        r_rot.x = (float)(Math::sin(workshop_anim_time * 1.4) * 0.03 + nod_pitch);
        r_rot.z = (float)(Math::cos(workshop_anim_time * 1.1) * 0.025);
        imported_robot_anchor->set_rotation(r_rot);
    }

    if (holo_globe_node != nullptr) holo_globe_node->rotate_y((float)(delta * 0.55));
    if (holo_globe_ring != nullptr) holo_globe_ring->rotate_z((float)(delta * 0.85));
    if (holo_arc_core_node != nullptr) holo_arc_core_node->rotate_z((float)(-delta * 1.1));

    for (size_t i = 0; i < holo_chart_bars.size(); i++) {
        MeshInstance3D *bar = holo_chart_bars[i];
        if (bar != nullptr) {
            Vector3 sc = bar->get_scale();
            sc.y = (float)(0.25 + 0.75 * Math::abs(Math::sin(workshop_anim_time * 3.4 + (double)i * 0.8)));
            bar->set_scale(sc);
        }
    }

    for (size_t j = 0; j < holo_hex_nodes.size(); j++) {
        MeshInstance3D *hx = holo_hex_nodes[j];
        if (hx != nullptr) {
            double base_y = hx->get_meta("base_y", 1.35);
            Vector3 pos = hx->get_position();
            pos.y = (float)(base_y + Math::sin(workshop_anim_time * 1.8 + (double)j * 1.1) * 0.035);
            hx->set_position(pos);
        }
    }

    if (switch_vfx_root != nullptr) {
        if (switch_vfx_timer > 0.0) {
            switch_vfx_timer -= delta;
            switch_vfx_root->set_visible(true);
            double progress = 1.0 - Math::clamp(switch_vfx_timer / 0.85, 0.0, 1.0);
            double env_scale = Math::sin(progress * Math_PI);
            Vector3 vpos = switch_vfx_root->get_position();
            vpos.y = (float)Math::lerp(0.35, 2.25, progress);
            switch_vfx_root->set_position(vpos);

            for (size_t r_idx = 0; r_idx < switch_vfx_rings.size(); r_idx++) {
                MeshInstance3D *ring = switch_vfx_rings[r_idx];
                if (ring != nullptr) {
                    double dir = (r_idx % 2 == 0) ? 1.0 : -1.0;
                    ring->rotate_y((float)(delta * (7.5 + (double)r_idx * 2.5) * dir));
                    ring->rotate_x((float)(delta * 2.4 * dir));
                    float s = (float)(Math::lerp(0.45, 1.35, env_scale) * (1.0 + (double)r_idx * 0.14));
                    ring->set_scale(Vector3(s, s, s));
                }
            }
        } else {
            switch_vfx_root->set_visible(false);
        }
    }

    for (const auto &p : white_dust_particles) {
        if (p.node != nullptr) {
            Vector3 pos;
            pos.y = (float)(p.base.y + Math::sin(workshop_anim_time * p.speed + p.phase) * 0.32);
            pos.x = (float)(p.base.x + Math::cos(workshop_anim_time * p.speed * 0.75 + p.phase) * 0.18);
            pos.z = (float)(p.base.z + Math::sin(workshop_anim_time * p.speed * 0.6 + p.phase) * 0.15);
            p.node->set_position(pos);
        }
    }
}

void MainWorkspaceCpp::_process_deep_work_2d(double delta, const String &hand_action, bool received_click, bool is_drag_held) {
    if (hand_action == "palm_swipe_up") {
        _return_to_hall_of_armor();
        return;
    }

    if (hand_action == "swipe_left") {
        _next_background();
    }

    float delta_y = current_cursor_pos.y - last_cursor_pos.y;

    _process_button_hover_and_click(start_btn, received_click, [this]() { _on_start_clicked(); });
    _process_button_hover_and_click(reset_btn, received_click, [this]() { _on_reset_clicked(); });
    _process_button_hover_and_click(pomo_btn, received_click, [this]() { _select_mode("pomo"); });
    _process_button_hover_and_click(short_break_btn, received_click, [this]() { _select_mode("short"); });
    _process_button_hover_and_click(long_break_btn, received_click, [this]() { _select_mode("long"); });

    _process_button_hover_and_click(settings_btn, received_click, [this]() { _on_settings_clicked(); });
    _process_button_hover_and_click(ok_btn, received_click, [this]() { _on_ok_clicked(); });
    _process_button_hover_and_click(music_btn, received_click, [this]() { _toggle_music_panel(); });

    if (music_panel != nullptr && music_panel->is_visible()) {
        for (size_t i = 0; i < card_data_list.size(); i++) {
            Control *btn_node = card_data_list[i].play_btn;
            int idx = (int)i;
            _process_button_hover_and_click(btn_node, received_click, [this, idx]() { _on_track_clicked(idx); });
        }
    }

    if (is_drag_held) {
        if (custom_time_panel != nullptr && custom_time_panel->is_visible()) {
            _process_tumbler_drag(hour_tumbler, 23, "h");
            _process_tumbler_drag(min_tumbler, 59, "m");
            _process_tumbler_drag(sec_tumbler, 59, "s");
        }

        if (music_panel != nullptr && music_panel->is_visible() && track_scroll != nullptr) {
            Rect2 panel_rect = Rect2(music_panel->get_global_position(), music_panel->get_size());
            if (panel_rect.has_point(current_cursor_pos)) {
                track_scroll->set_v_scroll(track_scroll->get_v_scroll() - (int)(delta_y * 10.0f));
            }
        }

        if (volume_slider != nullptr && volume_slider->is_visible_in_tree()) {
            Rect2 slider_rect = volume_slider->get_global_rect().grow(15.0f);
            if (slider_rect.has_point(current_cursor_pos)) {
                float slider_left = volume_slider->get_global_position().x;
                float slider_width = (volume_slider->get_size().x > 0.0f) ? volume_slider->get_size().x : 140.0f;
                float relative_x = current_cursor_pos.x - slider_left;
                double new_val = Math::clamp((double)(relative_x / slider_width), 0.0, 1.0);
                if (Math::abs(volume_slider->get_value() - new_val) > 0.001) {
                    volume_slider->set_value(new_val);
                    _on_volume_changed(new_val);
                }
            }
        }
    }

    if (is_timer_running) {
        time_left -= delta;
        if (time_left <= 0.0) {
            time_left = 0.0;
            is_timer_running = false;
            _update_start_button_text("start");
            _update_status("TIME'S UP! REST WELL.");
            _play_times_up_triple_beep();
        }
        _update_timer_display();
    } else {
        _update_timer_ring_color();
    }

    _update_realtime_wave_visualizer(delta);
}

void MainWorkspaceCpp::_build_procedural_hall_of_armor() {
    if (hub_3d == nullptr) return;

    Node *old_stage = hub_3d->get_node_or_null("GeneratedLabStage");
    if (old_stage != nullptr) old_stage->queue_free();

    white_dust_particles.clear();
    holo_chart_bars.clear();
    holo_hex_nodes.clear();
    switch_vfx_rings.clear();

    lab_stage_node = memnew(Node3D);
    lab_stage_node->set_name("GeneratedLabStage");
    hub_3d->add_child(lab_stage_node);

    WorldEnvironment *world_env = Object::cast_to<WorldEnvironment>(get_node_or_null("WorldEnvironment"));
    if (world_env != nullptr && world_env->get_environment().is_valid()) {
        Ref<Environment> env = world_env->get_environment();
        env->set_background(Environment::BG_COLOR);
        env->set_bg_color(Color(0.05f, 0.075f, 0.125f));
        env->set_tonemapper(Environment::TONE_MAPPER_FILMIC);
        env->set_tonemap_exposure(1.05f);
        env->set_ambient_source(Environment::AMBIENT_SOURCE_COLOR);
        env->set_ambient_light_color(Color(0.48f, 0.58f, 0.75f));
        env->set_ambient_light_energy(1.35f);
        env->set_glow_enabled(true);
        env->set_glow_intensity(0.28f);
        env->set_fog_enabled(true);
        env->set_fog_light_color(Color(0.06f, 0.11f, 0.19f));
        env->set_fog_density(0.011f);
    }

    Ref<PlaneMesh> floor_mesh;
    floor_mesh.instantiate();
    floor_mesh->set_size(Vector2(40.0f, 40.0f));
    Ref<StandardMaterial3D> floor_mat;
    floor_mat.instantiate();
    floor_mat->set_albedo(Color(0.085f, 0.115f, 0.175f));
    floor_mat->set_metallic(0.60f);
    floor_mat->set_roughness(0.34f);
    MeshInstance3D *floor_inst = memnew(MeshInstance3D);
    floor_inst->set_mesh(floor_mesh);
    floor_inst->set_material_override(floor_mat);
    lab_stage_node->add_child(floor_inst);

    Ref<StandardMaterial3D> dark_metal;
    dark_metal.instantiate();
    dark_metal->set_albedo(Color(0.14f, 0.17f, 0.24f));
    dark_metal->set_metallic(0.75f);
    dark_metal->set_roughness(0.35f);

    Ref<StandardMaterial3D> neon_cyan;
    neon_cyan.instantiate();
    neon_cyan->set_albedo(Color(0.0f, 0.85f, 1.0f));
    neon_cyan->set_feature(BaseMaterial3D::FEATURE_EMISSION, true);
    neon_cyan->set_emission(Color(0.0f, 0.85f, 1.0f));
    neon_cyan->set_emission_energy_multiplier(1.35f);

    Ref<StandardMaterial3D> cool_white_led;
    cool_white_led.instantiate();
    cool_white_led->set_albedo(Color(0.92f, 0.97f, 1.0f));
    cool_white_led->set_feature(BaseMaterial3D::FEATURE_EMISSION, true);
    cool_white_led->set_emission(Color(0.85f, 0.95f, 1.0f));
    cool_white_led->set_emission_energy_multiplier(2.1f);

    // Bục trung tâm (Podium)
    Ref<CylinderMesh> base_cyl;
    base_cyl.instantiate();
    base_cyl->set_top_radius(1.65f);
    base_cyl->set_bottom_radius(1.85f);
    base_cyl->set_height(0.14f);
    MeshInstance3D *base_inst = memnew(MeshInstance3D);
    base_inst->set_mesh(base_cyl);
    base_inst->set_material_override(dark_metal);
    base_inst->set_position(Vector3(0.0f, 0.07f, 0.0f));
    lab_stage_node->add_child(base_inst);

    Ref<TorusMesh> ring_torus;
    ring_torus.instantiate();
    ring_torus->set_inner_radius(1.48f);
    ring_torus->set_outer_radius(1.56f);
    MeshInstance3D *ring_inst = memnew(MeshInstance3D);
    ring_inst->set_mesh(ring_torus);
    ring_inst->set_material_override(neon_cyan);
    ring_inst->set_position(Vector3(0.0f, 0.15f, 0.0f));
    lab_stage_node->add_child(ring_inst);

    Ref<CylinderMesh> top_cyl;
    top_cyl.instantiate();
    top_cyl->set_top_radius(1.44f);
    top_cyl->set_bottom_radius(1.46f);
    top_cyl->set_height(0.08f);
    MeshInstance3D *top_inst = memnew(MeshInstance3D);
    top_inst->set_mesh(top_cyl);
    top_inst->set_material_override(dark_metal);
    top_inst->set_position(Vector3(0.0f, 0.18f, 0.0f));
    lab_stage_node->add_child(top_inst);

    // Vòng bàn xoay Hologram
    podium_turntable_ring = memnew(Node3D);
    podium_turntable_ring->set_name("PodiumTurntableRing");
    podium_turntable_ring->set_position(Vector3(0.0f, 0.225f, 0.0f));
    lab_stage_node->add_child(podium_turntable_ring);

    podium_turntable_mat.instantiate();
    podium_turntable_mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
    podium_turntable_mat->set_albedo(Color(0.1f, 0.92f, 1.0f, 0.45f));
    podium_turntable_mat->set_feature(BaseMaterial3D::FEATURE_EMISSION, true);
    podium_turntable_mat->set_emission(Color(0.1f, 0.92f, 1.0f));
    podium_turntable_mat->set_emission_energy_multiplier(1.2f);

    Ref<TorusMesh> tt_ring;
    tt_ring.instantiate();
    tt_ring->set_inner_radius(1.26f);
    tt_ring->set_outer_radius(1.32f);
    MeshInstance3D *tt_ring_inst = memnew(MeshInstance3D);
    tt_ring_inst->set_mesh(tt_ring);
    tt_ring_inst->set_material_override(podium_turntable_mat);
    podium_turntable_ring->add_child(tt_ring_inst);

    for (int tick_i = 0; tick_i < 12; tick_i++) {
        float t_ang = Math::deg_to_rad((float)tick_i * 30.0f);
        Ref<BoxMesh> tick_box;
        tick_box.instantiate();
        tick_box->set_size(Vector3(0.04f, 0.012f, 0.14f));
        MeshInstance3D *tick_inst = memnew(MeshInstance3D);
        tick_inst->set_mesh(tick_box);
        tick_inst->set_material_override(podium_turntable_mat);
        tick_inst->set_position(Vector3(Math::sin(t_ang) * 1.16f, 0.0f, Math::cos(t_ang) * 1.16f));
        Vector3 r = tick_inst->get_rotation();
        r.y = t_ang;
        tick_inst->set_rotation(r);
        podium_turntable_ring->add_child(tick_inst);
    }

    // Hiệu ứng vòng tròn năng lượng khi đổi giáp
    switch_vfx_root = memnew(Node3D);
    switch_vfx_root->set_name("ArmorSwitchRingsVFX");
    switch_vfx_root->set_position(Vector3(0.0f, 1.2f, 0.0f));
    switch_vfx_root->set_visible(false);
    lab_stage_node->add_child(switch_vfx_root);

    Ref<StandardMaterial3D> vfx_ring_mat;
    vfx_ring_mat.instantiate();
    vfx_ring_mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
    vfx_ring_mat->set_albedo(Color(0.15f, 0.95f, 1.0f, 0.88f));
    vfx_ring_mat->set_feature(BaseMaterial3D::FEATURE_EMISSION, true);
    vfx_ring_mat->set_emission(Color(0.15f, 0.95f, 1.0f));
    vfx_ring_mat->set_emission_energy_multiplier(2.4f);

    Vector3 ring_tilts[3] = {
        Vector3(12.0f, 0.0f, 8.0f),
        Vector3(-18.0f, 35.0f, -14.0f),
        Vector3(24.0f, -40.0f, 16.0f)
    };
    for (int r_i = 0; r_i < 3; r_i++) {
        Ref<TorusMesh> r_mesh;
        r_mesh.instantiate();
        r_mesh->set_inner_radius(1.15f + (float)r_i * 0.12f);
        r_mesh->set_outer_radius(1.19f + (float)r_i * 0.12f);
        MeshInstance3D *r_inst = memnew(MeshInstance3D);
        r_inst->set_mesh(r_mesh);
        r_inst->set_material_override(vfx_ring_mat);
        r_inst->set_rotation_degrees(ring_tilts[r_i]);
        switch_vfx_root->add_child(r_inst);
        switch_vfx_rings.push_back(r_inst);
    }

    Ref<StandardMaterial3D> pillar_light_mat;
    pillar_light_mat.instantiate();
    pillar_light_mat->set_albedo(Color(0.75f, 0.92f, 1.0f));
    pillar_light_mat->set_feature(BaseMaterial3D::FEATURE_EMISSION, true);
    pillar_light_mat->set_emission(Color(0.45f, 0.82f, 1.0f));
    pillar_light_mat->set_emission_energy_multiplier(1.15f);

    Ref<StandardMaterial3D> wall_mat;
    wall_mat.instantiate();
    wall_mat->set_albedo(Color(0.13f, 0.18f, 0.27f));
    wall_mat->set_metallic(0.55f);
    wall_mat->set_roughness(0.42f);

    // 4 Khoang vòng cung trung tâm
    int num_slots = 4;
    float radius = 5.2f;
    float angle_step = Math::deg_to_rad(24.0f);
    float start_angle = -((float)num_slots * angle_step) / 2.0f;

    for (int i = 0; i <= num_slots; i++) {
        float ang = start_angle + (float)i * angle_step;
        float px = Math::sin(ang) * radius;
        float pz = -Math::cos(ang) * radius + 1.0f;

        Ref<BoxMesh> p_mesh;
        p_mesh.instantiate();
        p_mesh->set_size(Vector3(0.10f, 3.6f, 0.18f));
        MeshInstance3D *p_inst = memnew(MeshInstance3D);
        p_inst->set_mesh(p_mesh);
        p_inst->set_material_override(pillar_light_mat);
        p_inst->set_position(Vector3(px, 1.8f, pz));
        Vector3 pr = p_inst->get_rotation();
        pr.y = -ang;
        p_inst->set_rotation(pr);
        lab_stage_node->add_child(p_inst);

        if (i < num_slots) {
            float mid_ang = ang + angle_step / 2.0f;
            float wx = Math::sin(mid_ang) * (radius + 0.35f);
            float wz = -Math::cos(mid_ang) * (radius + 0.35f) + 1.0f;
            Ref<BoxMesh> w_mesh;
            w_mesh.instantiate();
            w_mesh->set_size(Vector3(2.3f, 3.8f, 0.15f));
            MeshInstance3D *w_inst = memnew(MeshInstance3D);
            w_inst->set_mesh(w_mesh);
            w_inst->set_material_override(wall_mat);
            w_inst->set_position(Vector3(wx, 1.9f, wz));
            Vector3 wr = w_inst->get_rotation();
            wr.y = -mid_ang;
            w_inst->set_rotation(wr);
            lab_stage_node->add_child(w_inst);

            OmniLight3D *slot_light = memnew(OmniLight3D);
            slot_light->set_position(Vector3(Math::sin(mid_ang) * (radius - 0.75f), 2.3f, -Math::cos(mid_ang) * (radius - 0.75f) + 1.0f));
            slot_light->set_color(Color(0.85f, 0.93f, 1.0f));
            slot_light->set_param(Light3D::PARAM_ENERGY, 1.85f);
            slot_light->set_param(Light3D::PARAM_RANGE, 3.8f);
            lab_stage_node->add_child(slot_light);
        }
    }

    // Biển hiệu 3D "HALL OF ARMOR"
    Ref<BoxMesh> header_board;
    header_board.instantiate();
    header_board->set_size(Vector3(6.6f, 0.72f, 0.18f));
    MeshInstance3D *header_inst = memnew(MeshInstance3D);
    header_inst->set_mesh(header_board);
    header_inst->set_material_override(dark_metal);
    header_inst->set_position(Vector3(0.0f, 4.15f, -4.15f));
    lab_stage_node->add_child(header_inst);

    Ref<BoxMesh> header_line;
    header_line.instantiate();
    header_line->set_size(Vector3(6.6f, 0.05f, 0.21f));
    MeshInstance3D *header_line_inst = memnew(MeshInstance3D);
    header_line_inst->set_mesh(header_line);
    header_line_inst->set_material_override(neon_cyan);
    header_line_inst->set_position(Vector3(0.0f, 3.78f, -4.14f));
    lab_stage_node->add_child(header_line_inst);

    Label3D *title_3d = memnew(Label3D);
    title_3d->set_text("HALL OF ARMOR");
    title_3d->set_font_size(76);
    title_3d->set_outline_size(10);
    title_3d->set_modulate(Color(0.82f, 0.96f, 1.0f));
    title_3d->set_position(Vector3(0.0f, 4.22f, -4.04f));
    lab_stage_node->add_child(title_3d);

    Label3D *sub_3d = memnew(Label3D);
    sub_3d->set_text("STARK INDUSTRIES // MARK SERIES ARCHIVE");
    sub_3d->set_font_size(24);
    sub_3d->set_outline_size(4);
    sub_3d->set_modulate(Color(0.0f, 0.85f, 1.0f));
    sub_3d->set_position(Vector3(0.0f, 3.92f, -4.04f));
    lab_stage_node->add_child(sub_3d);

    // 2 Buồng Lab trưng bày giáp bên trái & phải
    float sides[2] = { -1.0f, 1.0f };
    for (int s_i = 0; s_i < 2; s_i++) {
        float side = sides[s_i];
        float side_rot_y = -side * Math::deg_to_rad(28.0f);
        Vector3 pod_center = Vector3(side * 4.35f, 0.0f, -1.25f);

        Ref<BoxMesh> desk_mesh;
        desk_mesh.instantiate();
        desk_mesh->set_size(Vector3(2.05f, 0.92f, 2.3f));
        MeshInstance3D *desk_inst = memnew(MeshInstance3D);
        desk_inst->set_mesh(desk_mesh);
        desk_inst->set_material_override(dark_metal);
        desk_inst->set_position(Vector3(pod_center.x, 0.46f, pod_center.z));
        Vector3 dr = desk_inst->get_rotation();
        dr.y = side_rot_y;
        desk_inst->set_rotation(dr);
        lab_stage_node->add_child(desk_inst);

        Ref<TorusMesh> side_ring;
        side_ring.instantiate();
        side_ring->set_inner_radius(0.76f);
        side_ring->set_outer_radius(0.85f);
        MeshInstance3D *side_ring_inst = memnew(MeshInstance3D);
        side_ring_inst->set_mesh(side_ring);
        side_ring_inst->set_material_override(neon_cyan);
        side_ring_inst->set_position(Vector3(pod_center.x, 0.93f, pod_center.z));
        lab_stage_node->add_child(side_ring_inst);

        Node3D *pod_root = memnew(Node3D);
        pod_root->set_position(Vector3(pod_center.x, 0.92f, pod_center.z));
        Vector3 pr_rot = pod_root->get_rotation();
        pr_rot.y = side_rot_y;
        pod_root->set_rotation(pr_rot);
        lab_stage_node->add_child(pod_root);

        Ref<BoxMesh> back_wall;
        back_wall.instantiate();
        back_wall->set_size(Vector3(2.15f, 3.15f, 0.14f));
        MeshInstance3D *back_wall_inst = memnew(MeshInstance3D);
        back_wall_inst->set_mesh(back_wall);
        back_wall_inst->set_material_override(wall_mat);
        back_wall_inst->set_position(Vector3(0.0f, 1.575f, -1.02f));
        pod_root->add_child(back_wall_inst);

        Ref<BoxMesh> cap_roof;
        cap_roof.instantiate();
        cap_roof->set_size(Vector3(2.25f, 0.14f, 1.95f));
        MeshInstance3D *cap_roof_inst = memnew(MeshInstance3D);
        cap_roof_inst->set_mesh(cap_roof);
        cap_roof_inst->set_material_override(dark_metal);
        cap_roof_inst->set_position(Vector3(0.0f, 3.18f, -0.15f));
        pod_root->add_child(cap_roof_inst);

        float edges[2] = { -1.02f, 1.02f };
        for (int e_i = 0; e_i < 2; e_i++) {
            float edge = edges[e_i];
            Ref<BoxMesh> edge_col;
            edge_col.instantiate();
            edge_col->set_size(Vector3(0.14f, 3.15f, 0.22f));
            MeshInstance3D *edge_col_inst = memnew(MeshInstance3D);
            edge_col_inst->set_mesh(edge_col);
            edge_col_inst->set_material_override(dark_metal);
            edge_col_inst->set_position(Vector3(edge, 1.575f, -0.95f));
            pod_root->add_child(edge_col_inst);

            Ref<BoxMesh> edge_led;
            edge_led.instantiate();
            edge_led->set_size(Vector3(0.06f, 2.95f, 0.06f));
            MeshInstance3D *edge_led_inst = memnew(MeshInstance3D);
            edge_led_inst->set_mesh(edge_led);
            edge_led_inst->set_material_override(pillar_light_mat);
            edge_led_inst->set_position(Vector3(edge, 1.575f, -0.82f));
            pod_root->add_child(edge_led_inst);
        }

        Label3D *pod_tag = memnew(Label3D);
        pod_tag->set_text((side < 0.0f) ? "PROTOTYPE // LEFT BAY" : "PROTOTYPE // RIGHT BAY");
        pod_tag->set_font_size(24);
        pod_tag->set_outline_size(5);
        pod_tag->set_modulate(Color(0.0f, 0.90f, 1.0f));
        pod_tag->set_position(Vector3(0.0f, 3.18f, 0.85f));
        pod_root->add_child(pod_tag);

        Ref<BoxMesh> screen_mesh;
        screen_mesh.instantiate();
        screen_mesh->set_size(Vector3(1.15f, 0.52f, 0.04f));
        Ref<StandardMaterial3D> screen_mat;
        screen_mat.instantiate();
        screen_mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
        screen_mat->set_albedo(Color(0.0f, 0.65f, 0.85f, 0.35f));
        screen_mat->set_feature(BaseMaterial3D::FEATURE_EMISSION, true);
        screen_mat->set_emission(Color(0.0f, 0.75f, 0.95f));
        screen_mat->set_emission_energy_multiplier(0.85f);
        MeshInstance3D *screen_inst = memnew(MeshInstance3D);
        screen_inst->set_mesh(screen_mesh);
        screen_inst->set_material_override(screen_mat);
        screen_inst->set_position(Vector3(0.0f, -0.25f, 1.22f));
        screen_inst->set_rotation_degrees(Vector3(-22.0f, 0.0f, 0.0f));
        pod_root->add_child(screen_inst);

        Label3D *side_lbl = memnew(Label3D);
        side_lbl->set_text((side < 0.0f) ? "BAY L-01 // CLASSIFIED\nSTATUS: LOCKED" : "BAY R-01 // CLASSIFIED\nSTATUS: LOCKED");
        side_lbl->set_font_size(22);
        side_lbl->set_modulate(Color(0.35f, 0.92f, 1.0f));
        side_lbl->set_position(Vector3(0.0f, -0.25f, 1.25f));
        side_lbl->set_rotation_degrees(Vector3(-22.0f, 0.0f, 0.0f));
        pod_root->add_child(side_lbl);

        OmniLight3D *side_spot = memnew(OmniLight3D);
        side_spot->set_position(Vector3(0.0f, 2.25f, 0.35f));
        side_spot->set_color(Color(0.88f, 0.96f, 1.0f));
        side_spot->set_param(Light3D::PARAM_ENERGY, 2.4f);
        side_spot->set_param(Light3D::PARAM_RANGE, 4.0f);
        pod_root->add_child(side_spot);
    }

    // Trần nhà công nghệ
    float roof_y = 5.65f;
    Ref<CylinderMesh> roof_mesh;
    roof_mesh.instantiate();
    roof_mesh->set_top_radius(9.0f);
    roof_mesh->set_bottom_radius(9.0f);
    roof_mesh->set_height(0.25f);
    MeshInstance3D *roof_inst = memnew(MeshInstance3D);
    roof_inst->set_mesh(roof_mesh);
    roof_inst->set_material_override(dark_metal);
    roof_inst->set_position(Vector3(0.0f, roof_y, -0.5f));
    lab_stage_node->add_child(roof_inst);

    float ring_rs[2] = { 3.2f, 5.4f };
    for (int rr = 0; rr < 2; rr++) {
        float ring_r = ring_rs[rr];
        Ref<TorusMesh> c_ring;
        c_ring.instantiate();
        c_ring->set_inner_radius(ring_r - 0.08f);
        c_ring->set_outer_radius(ring_r + 0.08f);
        MeshInstance3D *c_ring_inst = memnew(MeshInstance3D);
        c_ring_inst->set_mesh(c_ring);
        c_ring_inst->set_material_override(neon_cyan);
        c_ring_inst->set_position(Vector3(0.0f, roof_y - 0.14f, -0.4f));
        lab_stage_node->add_child(c_ring_inst);
    }

    for (int l_i = 0; l_i < 8; l_i++) {
        float l_ang = Math::deg_to_rad((float)l_i * 45.0f + 22.5f);
        float lx = Math::sin(l_ang) * 4.3f;
        float lz = -Math::cos(l_ang) * 4.3f - 0.4f;

        Ref<BoxMesh> fixture;
        fixture.instantiate();
        fixture->set_size(Vector3(0.95f, 0.12f, 0.42f));
        MeshInstance3D *fixture_inst = memnew(MeshInstance3D);
        fixture_inst->set_mesh(fixture);
        fixture_inst->set_material_override(dark_metal);
        fixture_inst->set_position(Vector3(lx, roof_y - 0.16f, lz));
        Vector3 fr = fixture_inst->get_rotation();
        fr.y = -l_ang;
        fixture_inst->set_rotation(fr);
        lab_stage_node->add_child(fixture_inst);

        Ref<BoxMesh> led_panel;
        led_panel.instantiate();
        led_panel->set_size(Vector3(0.84f, 0.04f, 0.32f));
        MeshInstance3D *led_panel_inst = memnew(MeshInstance3D);
        led_panel_inst->set_mesh(led_panel);
        led_panel_inst->set_material_override(cool_white_led);
        led_panel_inst->set_position(Vector3(lx, roof_y - 0.22f, lz));
        Vector3 lr = led_panel_inst->get_rotation();
        lr.y = -l_ang;
        led_panel_inst->set_rotation(lr);
        lab_stage_node->add_child(led_panel_inst);
    }

    float bar_xs[2] = { -1.55f, 1.55f };
    for (int bx = 0; bx < 2; bx++) {
        Ref<BoxMesh> long_bar;
        long_bar.instantiate();
        long_bar->set_size(Vector3(0.18f, 0.05f, 5.4f));
        MeshInstance3D *long_bar_inst = memnew(MeshInstance3D);
        long_bar_inst->set_mesh(long_bar);
        long_bar_inst->set_material_override(cool_white_led);
        long_bar_inst->set_position(Vector3(bar_xs[bx], roof_y - 0.18f, -0.5f));
        lab_stage_node->add_child(long_bar_inst);
    }

    SpotLight3D *main_top_spot = memnew(SpotLight3D);
    lab_stage_node->add_child(main_top_spot);
    main_top_spot->look_at_from_position(Vector3(0.0f, roof_y - 0.25f, 0.6f), Vector3(0.0f, 0.8f, 0.0f), Vector3(0, 1, 0));
    main_top_spot->set_color(Color(0.95f, 0.98f, 1.0f));
    main_top_spot->set_param(Light3D::PARAM_ENERGY, 4.6f);
    main_top_spot->set_param(Light3D::PARAM_RANGE, 12.0f);
    main_top_spot->set_param(Light3D::PARAM_SPOT_ANGLE, 48.0f);

    SpotLight3D *fill_light = memnew(SpotLight3D);
    lab_stage_node->add_child(fill_light);
    fill_light->look_at_from_position(Vector3(-3.0f, 3.4f, 3.2f), Vector3(0.0f, 1.3f, 0.0f), Vector3(0, 1, 0));
    fill_light->set_color(Color(0.82f, 0.92f, 1.0f));
    fill_light->set_param(Light3D::PARAM_ENERGY, 2.6f);
    fill_light->set_param(Light3D::PARAM_RANGE, 12.0f);
    fill_light->set_param(Light3D::PARAM_SPOT_ANGLE, 50.0f);

    SpotLight3D *rim_light = memnew(SpotLight3D);
    lab_stage_node->add_child(rim_light);
    rim_light->look_at_from_position(Vector3(0.0f, 3.8f, -2.4f), Vector3(0.0f, 1.5f, 0.0f), Vector3(0, 1, 0));
    rim_light->set_color(Color(0.35f, 0.90f, 1.0f));
    rim_light->set_param(Light3D::PARAM_ENERGY, 3.2f);
    rim_light->set_param(Light3D::PARAM_RANGE, 9.0f);
    rim_light->set_param(Light3D::PARAM_SPOT_ANGLE, 48.0f);

    // Các hạt bụi trắng bay lơ lửng
    Ref<SphereMesh> dust_mesh;
    dust_mesh.instantiate();
    dust_mesh->set_radius(0.013f);
    dust_mesh->set_height(0.026f);
    Ref<StandardMaterial3D> white_dust_mat;
    white_dust_mat.instantiate();
    white_dust_mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
    white_dust_mat->set_albedo(Color(1.0f, 1.0f, 1.0f, 0.85f));
    white_dust_mat->set_feature(BaseMaterial3D::FEATURE_EMISSION, true);
    white_dust_mat->set_emission(Color(0.95f, 0.98f, 1.0f));
    white_dust_mat->set_emission_energy_multiplier(1.65f);

    Ref<RandomNumberGenerator> rng;
    rng.instantiate();
    rng->set_seed(2026);
    for (int d = 0; d < 55; d++) {
        MeshInstance3D *d_inst = memnew(MeshInstance3D);
        d_inst->set_mesh(dust_mesh);
        d_inst->set_material_override(white_dust_mat);
        Vector3 p_pos = Vector3(rng->randf_range(-4.5f, 4.5f), rng->randf_range(0.35f, 4.6f), rng->randf_range(-2.2f, 2.2f));
        d_inst->set_position(p_pos);
        lab_stage_node->add_child(d_inst);
        white_dust_particles.push_back({
            d_inst,
            p_pos,
            rng->randf_range(0.7f, 1.6f),
            rng->randf_range(0.0f, (float)Math_TAU)
        });
    }

    // Cụm Hologram bên phải bục
    Node3D *holo_station = memnew(Node3D);
    holo_station->set_name("StarkHologramDisplay");
    holo_station->set_position(Vector3(2.75f, 0.0f, 1.45f));
    Vector3 hsr = holo_station->get_rotation();
    hsr.y = Math::deg_to_rad(-34.0f);
    holo_station->set_rotation(hsr);
    lab_stage_node->add_child(holo_station);

    Ref<CylinderMesh> proj_base;
    proj_base.instantiate();
    proj_base->set_top_radius(0.52f);
    proj_base->set_bottom_radius(0.62f);
    proj_base->set_height(0.12f);
    MeshInstance3D *proj_base_inst = memnew(MeshInstance3D);
    proj_base_inst->set_mesh(proj_base);
    proj_base_inst->set_material_override(dark_metal);
    proj_base_inst->set_position(Vector3(0.0f, 0.06f, 0.0f));
    holo_station->add_child(proj_base_inst);

    Ref<TorusMesh> proj_ring;
    proj_ring.instantiate();
    proj_ring->set_inner_radius(0.44f);
    proj_ring->set_outer_radius(0.49f);
    MeshInstance3D *proj_ring_inst = memnew(MeshInstance3D);
    proj_ring_inst->set_mesh(proj_ring);
    proj_ring_inst->set_material_override(neon_cyan);
    proj_ring_inst->set_position(Vector3(0.0f, 0.13f, 0.0f));
    holo_station->add_child(proj_ring_inst);

    Ref<StandardMaterial3D> holo_beam_mat;
    holo_beam_mat.instantiate();
    holo_beam_mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
    holo_beam_mat->set_blend_mode(BaseMaterial3D::BLEND_MODE_ADD);
    holo_beam_mat->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
    holo_beam_mat->set_cull_mode(BaseMaterial3D::CULL_DISABLED);
    holo_beam_mat->set_albedo(Color(0.0f, 0.85f, 1.0f, 0.08f));

    Ref<CylinderMesh> holo_cone;
    holo_cone.instantiate();
    holo_cone->set_top_radius(0.85f);
    holo_cone->set_bottom_radius(0.35f);
    holo_cone->set_height(1.15f);
    holo_cone->set_cap_top(false);
    holo_cone->set_cap_bottom(false);
    MeshInstance3D *holo_cone_inst = memnew(MeshInstance3D);
    holo_cone_inst->set_mesh(holo_cone);
    holo_cone_inst->set_material_override(holo_beam_mat);
    holo_cone_inst->set_position(Vector3(0.0f, 0.70f, 0.0f));
    holo_station->add_child(holo_cone_inst);

    Ref<StandardMaterial3D> holo_glass_mat;
    holo_glass_mat.instantiate();
    holo_glass_mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
    holo_glass_mat->set_albedo(Color(0.0f, 0.75f, 0.95f, 0.22f));
    holo_glass_mat->set_feature(BaseMaterial3D::FEATURE_EMISSION, true);
    holo_glass_mat->set_emission(Color(0.0f, 0.85f, 1.0f));
    holo_glass_mat->set_emission_energy_multiplier(0.85f);

    Ref<StandardMaterial3D> holo_wire_mat;
    holo_wire_mat.instantiate();
    holo_wire_mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
    holo_wire_mat->set_albedo(Color(0.35f, 0.96f, 1.0f, 0.92f));
    holo_wire_mat->set_feature(BaseMaterial3D::FEATURE_EMISSION, true);
    holo_wire_mat->set_emission(Color(0.25f, 0.92f, 1.0f));
    holo_wire_mat->set_emission_energy_multiplier(1.9f);

    holo_globe_node = memnew(Node3D);
    holo_globe_node->set_position(Vector3(-0.32f, 1.38f, 0.0f));
    holo_station->add_child(holo_globe_node);

    Ref<SphereMesh> globe_core;
    globe_core.instantiate();
    globe_core->set_radius(0.28f);
    globe_core->set_height(0.56f);
    MeshInstance3D *globe_core_inst = memnew(MeshInstance3D);
    globe_core_inst->set_mesh(globe_core);
    globe_core_inst->set_material_override(holo_glass_mat);
    holo_globe_node->add_child(globe_core_inst);

    float lat_ys[3] = { -0.18f, 0.0f, 0.18f };
    for (int ly = 0; ly < 3; ly++) {
        float lat_y = lat_ys[ly];
        float lat_r = Math::sqrt(Math::max(0.01f, 0.285f * 0.285f - lat_y * lat_y));
        Ref<TorusMesh> lat_t;
        lat_t.instantiate();
        lat_t->set_inner_radius(lat_r - 0.006f);
        lat_t->set_outer_radius(lat_r + 0.006f);
        MeshInstance3D *lat_inst = memnew(MeshInstance3D);
        lat_inst->set_mesh(lat_t);
        lat_inst->set_material_override(holo_wire_mat);
        lat_inst->set_position(Vector3(0.0f, lat_y, 0.0f));
        holo_globe_node->add_child(lat_inst);
    }

    for (int lon_i = 0; lon_i < 4; lon_i++) {
        Ref<TorusMesh> lon_t;
        lon_t.instantiate();
        lon_t->set_inner_radius(0.282f);
        lon_t->set_outer_radius(0.292f);
        MeshInstance3D *lon_inst = memnew(MeshInstance3D);
        lon_inst->set_mesh(lon_t);
        lon_inst->set_material_override(holo_wire_mat);
        lon_inst->set_rotation_degrees(Vector3(90.0f, (float)lon_i * 45.0f, 0.0f));
        holo_globe_node->add_child(lon_inst);
    }

    holo_globe_ring = memnew(Node3D);
    holo_globe_ring->set_position(Vector3(-0.32f, 1.38f, 0.0f));
    holo_globe_ring->set_rotation_degrees(Vector3(24.0f, 0.0f, -18.0f));
    holo_station->add_child(holo_globe_ring);

    Ref<TorusMesh> orbit_t;
    orbit_t.instantiate();
    orbit_t->set_inner_radius(0.37f);
    orbit_t->set_outer_radius(0.388f);
    MeshInstance3D *orbit_inst = memnew(MeshInstance3D);
    orbit_inst->set_mesh(orbit_t);
    orbit_inst->set_material_override(holo_wire_mat);
    holo_globe_ring->add_child(orbit_inst);

    holo_arc_core_node = memnew(Node3D);
    holo_arc_core_node->set_position(Vector3(0.36f, 1.38f, 0.05f));
    holo_arc_core_node->set_rotation_degrees(Vector3(90.0f, 0.0f, 0.0f));
    holo_station->add_child(holo_arc_core_node);

    Ref<TorusMesh> arc_outer;
    arc_outer.instantiate();
    arc_outer->set_inner_radius(0.23f);
    arc_outer->set_outer_radius(0.27f);
    MeshInstance3D *arc_outer_inst = memnew(MeshInstance3D);
    arc_outer_inst->set_mesh(arc_outer);
    arc_outer_inst->set_material_override(holo_wire_mat);
    holo_arc_core_node->add_child(arc_outer_inst);

    Ref<TorusMesh> arc_inner;
    arc_inner.instantiate();
    arc_inner->set_inner_radius(0.09f);
    arc_inner->set_outer_radius(0.12f);
    MeshInstance3D *arc_inner_inst = memnew(MeshInstance3D);
    arc_inner_inst->set_mesh(arc_inner);
    arc_inner_inst->set_material_override(cool_white_led);
    holo_arc_core_node->add_child(arc_inner_inst);

    Ref<StandardMaterial3D> copper_holo_mat;
    copper_holo_mat.instantiate();
    copper_holo_mat->set_albedo(Color(0.95f, 0.62f, 0.28f));
    copper_holo_mat->set_feature(BaseMaterial3D::FEATURE_EMISSION, true);
    copper_holo_mat->set_emission(Color(0.95f, 0.55f, 0.20f));
    copper_holo_mat->set_emission_energy_multiplier(1.4f);

    for (int coil_i = 0; coil_i < 10; coil_i++) {
        float c_ang = Math::deg_to_rad((float)coil_i * 36.0f);
        Ref<BoxMesh> coil_box;
        coil_box.instantiate();
        coil_box->set_size(Vector3(0.05f, 0.05f, 0.07f));
        MeshInstance3D *coil_inst = memnew(MeshInstance3D);
        coil_inst->set_mesh(coil_box);
        coil_inst->set_material_override(copper_holo_mat);
        coil_inst->set_position(Vector3(Math::cos(c_ang) * 0.18f, 0.0f, Math::sin(c_ang) * 0.18f));
        Vector3 cr = coil_inst->get_rotation();
        cr.y = -c_ang;
        coil_inst->set_rotation(cr);
        holo_arc_core_node->add_child(coil_inst);
    }

    Ref<BoxMesh> chart_pane;
    chart_pane.instantiate();
    chart_pane->set_size(Vector3(0.76f, 0.34f, 0.015f));
    MeshInstance3D *chart_pane_inst = memnew(MeshInstance3D);
    chart_pane_inst->set_mesh(chart_pane);
    chart_pane_inst->set_material_override(holo_glass_mat);
    chart_pane_inst->set_position(Vector3(0.0f, 0.88f, 0.14f));
    chart_pane_inst->set_rotation_degrees(Vector3(-18.0f, 0.0f, 0.0f));
    holo_station->add_child(chart_pane_inst);

    for (int b_i = 0; b_i < 8; b_i++) {
        Ref<BoxMesh> bar_m;
        bar_m.instantiate();
        bar_m->set_size(Vector3(0.045f, 0.20f, 0.02f));
        MeshInstance3D *bar_inst = memnew(MeshInstance3D);
        bar_inst->set_mesh(bar_m);
        bar_inst->set_material_override(holo_wire_mat);
        bar_inst->set_position(Vector3(-0.26f + (float)b_i * 0.075f, 0.88f, 0.16f));
        bar_inst->set_rotation_degrees(Vector3(-18.0f, 0.0f, 0.0f));
        holo_station->add_child(bar_inst);
        holo_chart_bars.push_back(bar_inst);
    }

    Vector3 hex_offsets[4] = {
        Vector3(-0.62f, 1.72f, -0.05f),
        Vector3(0.64f, 1.75f, -0.05f),
        Vector3(-0.58f, 1.08f, 0.08f),
        Vector3(0.62f, 1.06f, 0.08f)
    };
    for (int h_i = 0; h_i < 4; h_i++) {
        Vector3 h_pos = hex_offsets[h_i];
        Ref<CylinderMesh> hex_m;
        hex_m.instantiate();
        hex_m->set_top_radius(0.11f);
        hex_m->set_bottom_radius(0.11f);
        hex_m->set_height(0.015f);
        hex_m->set_radial_segments(6);
        MeshInstance3D *hex_inst = memnew(MeshInstance3D);
        hex_inst->set_mesh(hex_m);
        hex_inst->set_material_override(holo_glass_mat);
        hex_inst->set_position(h_pos);
        hex_inst->set_rotation_degrees(Vector3(90.0f, 0.0f, 0.0f));
        hex_inst->set_meta("base_y", h_pos.y);
        holo_station->add_child(hex_inst);
        holo_hex_nodes.push_back(hex_inst);
    }
}

void MainWorkspaceCpp::_build_3d_hologram_button() {
    if (hub_3d == nullptr) return;
    if (holo_btn_root != nullptr) holo_btn_root->queue_free();

    holo_btn_root = memnew(Node3D);
    holo_btn_root->set_name("HoloButton3D");
    holo_btn_root->set_position(Vector3(1.85f, 2.25f, 0.75f));
    holo_btn_root->set_rotation_degrees(Vector3(0.0f, -22.0f, 0.0f));
    holo_btn_root->set_scale(Vector3());
    holo_btn_root->set_visible(false);
    hub_3d->add_child(holo_btn_root);

    Ref<BoxMesh> panel_mesh;
    panel_mesh.instantiate();
    panel_mesh->set_size(Vector3(2.25f, 0.62f, 0.06f));
    holo_btn_panel_mat.instantiate();
    holo_btn_panel_mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
    holo_btn_panel_mat->set_albedo(Color(0.02f, 0.14f, 0.22f, 0.88f));
    holo_btn_panel_mat->set_feature(BaseMaterial3D::FEATURE_EMISSION, true);
    holo_btn_panel_mat->set_emission(Color(0.0f, 0.35f, 0.48f));
    holo_btn_panel_mat->set_emission_energy_multiplier(0.55f);

    MeshInstance3D *panel_inst = memnew(MeshInstance3D);
    panel_inst->set_mesh(panel_mesh);
    panel_inst->set_material_override(holo_btn_panel_mat);
    holo_btn_root->add_child(panel_inst);

    holo_btn_border_mat.instantiate();
    holo_btn_border_mat->set_albedo(Color(0.0f, 0.88f, 1.0f));
    holo_btn_border_mat->set_feature(BaseMaterial3D::FEATURE_EMISSION, true);
    holo_btn_border_mat->set_emission(Color(0.0f, 0.88f, 1.0f));
    holo_btn_border_mat->set_emission_energy_multiplier(1.25f);

    Vector3 border_sizes[4] = {
        Vector3(2.32f, 0.04f, 0.09f),
        Vector3(2.32f, 0.04f, 0.09f),
        Vector3(0.04f, 0.68f, 0.09f),
        Vector3(0.04f, 0.68f, 0.09f)
    };
    Vector3 border_pos[4] = {
        Vector3(0.0f, 0.32f, 0.0f),
        Vector3(0.0f, -0.32f, 0.0f),
        Vector3(-1.14f, 0.0f, 0.0f),
        Vector3(1.14f, 0.0f, 0.0f)
    };
    for (int b = 0; b < 4; b++) {
        Ref<BoxMesh> b_mesh;
        b_mesh.instantiate();
        b_mesh->set_size(border_sizes[b]);
        MeshInstance3D *b_inst = memnew(MeshInstance3D);
        b_inst->set_mesh(b_mesh);
        b_inst->set_material_override(holo_btn_border_mat);
        b_inst->set_position(border_pos[b]);
        holo_btn_root->add_child(b_inst);
    }

    holo_btn_label = memnew(Label3D);
    holo_btn_label->set_text("TASK MANAGER");
    holo_btn_label->set_font_size(44);
    holo_btn_label->set_outline_size(8);
    holo_btn_label->set_modulate(Color(0.95f, 0.99f, 1.0f));
    holo_btn_label->set_position(Vector3(0.24f, 0.0f, 0.05f));
    holo_btn_root->add_child(holo_btn_label);

    holo_lock_group = memnew(Node3D);
    holo_lock_group->set_name("ChainLockGroup");
    holo_lock_group->set_position(Vector3(-0.82f, 0.0f, 0.06f));
    holo_btn_root->add_child(holo_lock_group);

    Ref<StandardMaterial3D> chain_mat;
    chain_mat.instantiate();
    chain_mat->set_albedo(Color(0.65f, 0.72f, 0.80f));
    chain_mat->set_metallic(0.85f);
    chain_mat->set_roughness(0.28f);

    for (int k = -3; k <= 3; k++) {
        Ref<TorusMesh> link_mesh;
        link_mesh.instantiate();
        link_mesh->set_inner_radius(0.028f);
        link_mesh->set_outer_radius(0.048f);
        MeshInstance3D *link_inst = memnew(MeshInstance3D);
        link_inst->set_mesh(link_mesh);
        link_inst->set_material_override(chain_mat);
        float t = (float)k / 3.0f;
        link_inst->set_position(Vector3(Math::sin(t * 1.5f) * 0.14f, t * 0.24f, 0.01f));
        link_inst->set_rotation_degrees(Vector3((k % 2 == 0) ? 90.0f : 25.0f, 0.0f, 15.0f));
        holo_lock_group->add_child(link_inst);
    }

    Ref<StandardMaterial3D> padlock_gold;
    padlock_gold.instantiate();
    padlock_gold->set_albedo(Color(1.0f, 0.75f, 0.15f));
    padlock_gold->set_metallic(0.85f);
    padlock_gold->set_roughness(0.25f);
    padlock_gold->set_feature(BaseMaterial3D::FEATURE_EMISSION, true);
    padlock_gold->set_emission(Color(0.9f, 0.5f, 0.05f));
    padlock_gold->set_emission_energy_multiplier(0.85f);

    Ref<BoxMesh> lock_body_mesh;
    lock_body_mesh.instantiate();
    lock_body_mesh->set_size(Vector3(0.20f, 0.22f, 0.08f));
    MeshInstance3D *lock_body = memnew(MeshInstance3D);
    lock_body->set_mesh(lock_body_mesh);
    lock_body->set_material_override(padlock_gold);
    lock_body->set_position(Vector3(0.0f, -0.05f, 0.03f));
    holo_lock_group->add_child(lock_body);

    Ref<TorusMesh> shackle_mesh;
    shackle_mesh.instantiate();
    shackle_mesh->set_inner_radius(0.055f);
    shackle_mesh->set_outer_radius(0.082f);
    MeshInstance3D *shackle = memnew(MeshInstance3D);
    shackle->set_mesh(shackle_mesh);
    shackle->set_material_override(chain_mat);
    shackle->set_position(Vector3(0.0f, 0.08f, 0.03f));
    shackle->set_rotation_degrees(Vector3(90.0f, 0.0f, 0.0f));
    holo_lock_group->add_child(shackle);
}

bool MainWorkspaceCpp::_is_armor_unlocked(int idx) const {
    return idx == 3;
}

void MainWorkspaceCpp::_update_holo_button_for_armor(int idx) {
    if (holo_btn_label == nullptr || holo_lock_group == nullptr) return;

    if (_is_armor_unlocked(idx)) {
        holo_btn_label->set_text("DEEPWORK");
        Vector3 lp = holo_btn_label->get_position();
        lp.x = 0.0f;
        holo_btn_label->set_position(lp);
        holo_lock_group->set_visible(false);
        holo_btn_panel_mat->set_albedo(Color(0.02f, 0.18f, 0.28f, 0.92f));
        holo_btn_panel_mat->set_emission(Color(0.0f, 0.45f, 0.62f));
        holo_btn_border_mat->set_albedo(Color(0.0f, 0.92f, 1.0f));
        holo_btn_border_mat->set_emission(Color(0.0f, 0.92f, 1.0f));
    } else {
        const char *names[6] = { "TASK MANAGER", "EBOOK", "TRAVIS", "DEEPWORK", "UNKNOWN", "UNKNOWN" };
        holo_btn_label->set_text((idx >= 0 && idx < 6) ? names[idx] : "UNKNOWN");
        Vector3 lp = holo_btn_label->get_position();
        lp.x = 0.24f;
        holo_btn_label->set_position(lp);
        holo_lock_group->set_visible(true);
        holo_btn_panel_mat->set_albedo(Color(0.20f, 0.08f, 0.08f, 0.90f));
        holo_btn_panel_mat->set_emission(Color(0.55f, 0.18f, 0.10f));
        holo_btn_border_mat->set_albedo(Color(0.95f, 0.42f, 0.18f));
        holo_btn_border_mat->set_emission(Color(0.95f, 0.42f, 0.18f));
    }
}

void MainWorkspaceCpp::_init_hub_3d() {
    hub_state = HALL_OF_ARMOR;
    _set_hub_bgm_active(true);
    _sync_mode_to_python();
    if (hand_cursor_2d != nullptr) hand_cursor_2d->set_visible(false);
    if (hub_3d != nullptr) hub_3d->set_visible(true);
    if (lab_stage_node != nullptr) lab_stage_node->set_visible(true);
    if (armor_carousel != nullptr) armor_carousel->set_visible(true);
    if (ui_hub_3d != nullptr) ui_hub_3d->set_visible(false);
    if (ui_deep_work != nullptr) {
        ui_deep_work->set_visible(false);
        TypedArray<Node> children = ui_deep_work->get_children();
        for (int i = 0; i < children.size(); i++) {
            CanvasItem *ci = Object::cast_to<CanvasItem>(children[i]);
            if (ci != nullptr) {
                Color mod = ci->get_modulate();
                mod.a = 1.0f;
                ci->set_modulate(mod);
            }
        }
    }
    if (arc_reactor != nullptr) arc_reactor->set_visible(false);

    if (camera_pivot != nullptr) {
        camera_pivot->set_position(Vector3(0.0f, 1.25f, 0.0f));
        camera_pivot->set_rotation(Vector3());
    }
    if (camera_3d != nullptr) {
        camera_3d->set_position(Vector3(0.0f, 0.25f, 4.4f));
        camera_3d->set_rotation(Vector3());
        camera_3d->set_fov(75.0f);
        camera_3d->set_current(true);
    }

    armor_anchors.clear();
    armor_slot_positions.clear();
    base_armor_scales.clear();
    target_armor_yaw = 0.0;
    current_armor_yaw = 0.0;

    if (armor_carousel != nullptr) {
        armor_carousel->set_position(Vector3());
        std::vector<Node3D *> raw_models;
        TypedArray<Node> children = armor_carousel->get_children();
        for (int i = 0; i < children.size(); i++) {
            Node *child = Object::cast_to<Node>(children[i]);
            if (child == nullptr || child->get_name() == StringName("Sketchfab_Scene")) continue;
            if (String(child->get_name()).begins_with("ArmorAnchor_")) {
                Node3D *inner = Object::cast_to<Node3D>(child->get_child(0));
                if (inner != nullptr) {
                    inner->reparent(armor_carousel);
                    raw_models.push_back(inner);
                }
                child->queue_free();
            } else if (Node3D *n3d = Object::cast_to<Node3D>(child)) {
                raw_models.push_back(n3d);
            }
        }

        int count = (int)raw_models.size();
        int center_slots = 4;
        float radius = 5.0f;
        float angle_step = Math::deg_to_rad(24.0f);
        float start_angle = -((float)center_slots * angle_step) / 2.0f;

        for (int i = 0; i < count; i++) {
            Node3D *raw_model = raw_models[i];
            String model_name_lower = String(raw_model->get_name()).to_lower();

            Node3D *anchor = memnew(Node3D);
            anchor->set_name(vformat("ArmorAnchor_%d", i));
            armor_carousel->add_child(anchor);
            raw_model->reparent(anchor);

            Vector3 slot_pos;
            float slot_rot_y = 0.0f;

            if (i < center_slots) {
                float mid_ang = start_angle + (float)i * angle_step + angle_step / 2.0f;
                float sx = Math::sin(mid_ang) * radius;
                float sz = -Math::cos(mid_ang) * radius + 1.0f;
                slot_pos = Vector3(sx, 0.0f, sz);
                slot_rot_y = -mid_ang;

                raw_model->set_position(Vector3());
                _auto_fit_legacy_mark(raw_model, 2.35);
                _refine_armor_materials(raw_model);
            } else {
                float side = (i % 2 == 0) ? -1.0f : 1.0f;
                slot_pos = Vector3(side * 4.35f, 0.94f, -1.25f);
                slot_rot_y = -side * Math::deg_to_rad(28.0f);

                bool is_spider = (model_name_lower.contains("spider") || i == 5);
                double target_h = is_spider ? 4.05 : 2.25;
                double base_yaw_deg = is_spider ? 0.0 : 90.0;

                _normalize_new_model_pivot_based(raw_model, target_h, base_yaw_deg);
                _refine_armor_materials(raw_model);
                _hide_artifact_line_surfaces(raw_model);
            }

            anchor->set_position(slot_pos);
            anchor->set_rotation(Vector3(0.0f, slot_rot_y, 0.0f));
            anchor->set_scale(Vector3(1, 1, 1));
            anchor->set_meta("slot_rot_y", slot_rot_y);

            armor_anchors.push_back(anchor);
            armor_slot_positions.push_back(slot_pos);
            base_armor_scales.push_back(Vector3(1, 1, 1));
        }

        _move_armor_to_podium(current_armor_idx, true);
        _update_holo_button_for_armor(current_armor_idx);
    }
}

void MainWorkspaceCpp::_auto_fit_legacy_mark(Node3D *model, double target_height) {
    TypedArray<Node> meshes = model->find_children("*", "MeshInstance3D", true, false);
    float min_y = INFINITY;
    float max_y = -INFINITY;
    float center_x = 0.0f;
    float center_z = 0.0f;
    int valid_count = 0;

    for (int i = 0; i < meshes.size(); i++) {
        MeshInstance3D *m = Object::cast_to<MeshInstance3D>(meshes[i]);
        if (m != nullptr && m->get_mesh().is_valid()) {
            AABB aabb = m->get_global_transform().xform(m->get_aabb());
            min_y = Math::min(min_y, aabb.position.y);
            max_y = Math::max(max_y, aabb.position.y + aabb.size.y);
            center_x += aabb.get_center().x;
            center_z += aabb.get_center().z;
            valid_count++;
        }
    }

    if (valid_count > 0 && (max_y - min_y) > 0.001f) {
        float current_h = max_y - min_y;
        float scale_factor = (float)target_height / current_h;
        model->set_scale(model->get_scale() * scale_factor);

        float new_min_y = INFINITY;
        float new_cx = 0.0f;
        float new_cz = 0.0f;
        for (int i = 0; i < meshes.size(); i++) {
            MeshInstance3D *m = Object::cast_to<MeshInstance3D>(meshes[i]);
            if (m != nullptr && m->get_mesh().is_valid()) {
                AABB aabb = m->get_global_transform().xform(m->get_aabb());
                new_min_y = Math::min(new_min_y, aabb.position.y);
                new_cx += aabb.get_center().x;
                new_cz += aabb.get_center().z;
            }
        }
        new_cx /= (float)valid_count;
        new_cz /= (float)valid_count;

        Vector3 mgp = model->get_global_position();
        model->set_global_position(mgp + Vector3(
            mgp.x - new_cx,
            mgp.y - new_min_y,
            mgp.z - new_cz
        ));
    }
}

void MainWorkspaceCpp::_hide_artifact_line_surfaces(Node3D *model) {
    Ref<StandardMaterial3D> invisible_mat;
    invisible_mat.instantiate();
    invisible_mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
    invisible_mat->set_albedo(Color(0, 0, 0, 0));
    invisible_mat->set_flag(BaseMaterial3D::FLAG_DISABLE_DEPTH_TEST, true);

    TypedArray<Node> meshes = model->find_children("*", "MeshInstance3D", true, false);
    for (int i = 0; i < meshes.size(); i++) {
        MeshInstance3D *m = Object::cast_to<MeshInstance3D>(meshes[i]);
        if (m != nullptr && m->get_mesh().is_valid()) {
            Ref<Mesh> mesh = m->get_mesh();
            for (int surf = 0; surf < mesh->get_surface_count(); surf++) {
                Array arrays = mesh->surface_get_arrays(surf);
                if (arrays.size() > Mesh::ARRAY_VERTEX) {
                    PackedVector3Array verts = arrays[Mesh::ARRAY_VERTEX];
                    if (verts.is_empty()) continue;
                    Vector3 s_min = Vector3(INFINITY, INFINITY, INFINITY);
                    Vector3 s_max = Vector3(-INFINITY, -INFINITY, -INFINITY);
                    Transform3D gx = m->get_global_transform();
                    for (int v_i = 0; v_i < verts.size(); v_i++) {
                        Vector3 wp = gx.xform(verts[v_i]);
                        s_min = s_min.min(wp);
                        s_max = s_max.max(wp);
                    }
                    Vector3 sz = s_max - s_min;
                    bool is_thin_vertical_line = (sz.y > 0.35f && sz.x < 0.12f && sz.z < 0.12f);
                    bool is_far_outlier = (Math::abs((s_min.x + s_max.x) * 0.5f - model->get_global_position().x) > 1.8f);
                    if (is_thin_vertical_line || is_far_outlier) {
                        m->set_surface_override_material(surf, invisible_mat);
                    }
                }
            }
        }
    }
}

void MainWorkspaceCpp::_normalize_new_model_pivot_based(Node3D *model, double target_height, double base_yaw_deg) {
    model->set_position(Vector3());
    model->set_rotation(Vector3(0.0f, Math::deg_to_rad((float)base_yaw_deg), 0.0f));
    model->set_scale(Vector3(1, 1, 1));

    TypedArray<Node> meshes = model->find_children("*", "MeshInstance3D", true, false);
    float min_y = INFINITY;
    float max_y = -INFINITY;
    bool found_core_verts = false;

    for (int i = 0; i < meshes.size(); i++) {
        MeshInstance3D *m = Object::cast_to<MeshInstance3D>(meshes[i]);
        if (m != nullptr && m->get_mesh().is_valid()) {
            Transform3D rel_xform;
            Node *curr = m;
            while (curr != nullptr && curr != model->get_parent()) {
                Node3D *c3d = Object::cast_to<Node3D>(curr);
                if (c3d != nullptr) {
                    rel_xform = c3d->get_transform() * rel_xform;
                }
                curr = curr->get_parent();
            }

            Ref<Mesh> mesh = m->get_mesh();
            for (int surf = 0; surf < mesh->get_surface_count(); surf++) {
                Array arrays = mesh->surface_get_arrays(surf);
                if (arrays.size() > Mesh::ARRAY_VERTEX) {
                    PackedVector3Array verts = arrays[Mesh::ARRAY_VERTEX];
                    for (int v_i = 0; v_i < verts.size(); v_i++) {
                        Vector3 p = rel_xform.xform(verts[v_i]);
                        if (Math::abs(p.x) < 1.35f && Math::abs(p.z) < 1.35f) {
                            min_y = Math::min(min_y, p.y);
                            max_y = Math::max(max_y, p.y);
                            found_core_verts = true;
                        }
                    }
                }
            }
        }
    }

    if (found_core_verts && (max_y - min_y) > 0.0001f) {
        float s = (float)target_height / (max_y - min_y);
        model->set_scale(Vector3(s, s, s));
        model->set_position(Vector3(0.0f, -min_y * s, 0.0f));
    }
}

void MainWorkspaceCpp::_refine_armor_materials(Node *node) {
    TypedArray<Node> meshes = node->find_children("*", "MeshInstance3D", true, false);
    for (int i = 0; i < meshes.size(); i++) {
        MeshInstance3D *m = Object::cast_to<MeshInstance3D>(meshes[i]);
        if (m != nullptr && m->get_mesh().is_valid()) {
            int surf_count = m->get_mesh()->get_surface_count();
            for (int s_idx = 0; s_idx < surf_count; s_idx++) {
                Ref<Material> mat = m->get_active_material(s_idx);
                StandardMaterial3D *std_mat = Object::cast_to<StandardMaterial3D>(mat.ptr());
                if (std_mat != nullptr) {
                    Ref<StandardMaterial3D> dup_mat = std_mat->duplicate();
                    dup_mat->set_roughness(Math::clamp(dup_mat->get_roughness(), 0.28f, 0.55f));
                    dup_mat->set_metallic(Math::clamp(dup_mat->get_metallic(), 0.45f, 0.82f));
                    if (dup_mat->get_feature(BaseMaterial3D::FEATURE_EMISSION)) {
                        dup_mat->set_emission_energy_multiplier(Math::min(dup_mat->get_emission_energy_multiplier(), 1.35f));
                    }
                    m->set_surface_override_material(s_idx, dup_mat);
                }
            }
        }
    }
}

void MainWorkspaceCpp::_process_hub_3d(double delta, const String &hand_action, const String &hand_pose, bool received_click) {
    if (armor_anchors.empty()) return;
    Node3D *active_anchor = armor_anchors[current_armor_idx];
    Vector3 base_scale = base_armor_scales[current_armor_idx];
    String pose_lower = hand_pose.to_lower().strip_edges();
    Input *inp = Input::get_singleton();

    if (pose_lower == "spread" || inp->is_action_just_released("ui_up")) {
        if (target_zoom_mult < MAX_ZOOM_MULT) {
            _play_sfx("zoom", 0.98, 1.02);
        }
        target_zoom_mult = MAX_ZOOM_MULT;
    } else if (pose_lower == "fist" || inp->is_action_just_released("ui_down")) {
        if (target_zoom_mult > 1.0) {
            _play_sfx("zoomout", 0.98, 1.02, 0.60);
        }
        target_zoom_mult = 1.0;
        target_armor_yaw = 0.0;
    }

    current_zoom_mult = Math::lerp(current_zoom_mult, target_zoom_mult, delta * 8.0);
    active_anchor->set_scale(base_scale * (float)current_zoom_mult);
    active_anchor->set_position(podium_pos);

    if (camera_3d != nullptr) {
        double zoom_t = (current_zoom_mult - 1.0) / (MAX_ZOOM_MULT - 1.0);
        double target_cam_y = Math::lerp(0.25, 1.35, zoom_t);
        double target_cam_z = Math::lerp(4.4, 5.85, zoom_t);
        Vector3 cpos = camera_3d->get_position();
        cpos.y = (float)Math::lerp((double)cpos.y, target_cam_y, delta * 8.0);
        cpos.z = (float)Math::lerp((double)cpos.z, target_cam_z, delta * 8.0);
        camera_3d->set_position(cpos);
    }

    bool is_zoomed = (target_zoom_mult > 1.2);
    bool is_hovering_btn = false;
    bool is_pointing_finger = _is_one_finger_pointing(hand_pose);

    if (holo_btn_root != nullptr && camera_3d != nullptr) {
        Vector3 target_btn_scale = is_zoomed ? Vector3(1, 1, 1) : Vector3();
        if (is_zoomed) {
            holo_btn_root->set_visible(true);
        }

        Vector2 btn_screen_pos = camera_3d->unproject_position(holo_btn_root->get_global_position());
        is_hovering_btn = is_zoomed && has_active_hand && is_pointing_finger && (current_cursor_pos.distance_to(btn_screen_pos) < 70.0f);

        double hover_mult = is_hovering_btn ? 1.18 : 1.0;
        holo_btn_hover_scale = Math::lerp(holo_btn_hover_scale, hover_mult, delta * 12.0);
        holo_btn_root->set_scale(holo_btn_root->get_scale().lerp(target_btn_scale * (float)holo_btn_hover_scale, (float)(delta * 10.0)));

        if (holo_btn_border_mat.is_valid() && holo_btn_panel_mat.is_valid()) {
            holo_btn_border_mat->set_emission_energy_multiplier((float)Math::lerp(
                (double)holo_btn_border_mat->get_emission_energy_multiplier(),
                is_hovering_btn ? 2.3 : 1.25,
                delta * 10.0
            ));
            holo_btn_panel_mat->set_emission_energy_multiplier((float)Math::lerp(
                (double)holo_btn_panel_mat->get_emission_energy_multiplier(),
                is_hovering_btn ? 1.15 : 0.55,
                delta * 10.0
            ));
        }

        if (!is_zoomed && holo_btn_root->get_scale().x < 0.03f) {
            holo_btn_root->set_visible(false);
        }

        Vector3 bpos = holo_btn_root->get_position();
        if (holo_shake_timer > 0.0) {
            holo_shake_timer -= delta;
            bpos.x = 1.85f + (float)(Math::sin(holo_shake_timer * 55.0) * 0.07);
        } else {
            bpos.x = 1.85f;
        }
        holo_btn_root->set_position(bpos);

        if (is_hovering_btn && received_click) {
            if (_is_armor_unlocked(current_armor_idx)) {
                _begin_access_granted_sequence();
            } else {
                _play_sfx("access_denied", 0.96, 1.04);
                holo_shake_timer = 0.35;
            }
        }
    }

    bool is_spread_rotating = false;
    if (is_zoomed) {
        bool spread_active = (pose_lower == "spread") || inp->is_mouse_button_pressed(MOUSE_BUTTON_LEFT);
        if (has_active_hand && spread_active && !is_hovering_btn) {
            double delta_norm_x = (double)(target_screen_pos.x - current_cursor_pos.x) / Math::max((double)get_viewport()->get_visible_rect().size.x, 1.0);
            if (Math::abs(delta_norm_x) > 0.001) {
                target_armor_yaw += delta_norm_x * 62.0;
                is_spread_rotating = true;
            }

            double offset_from_center = raw_hand_norm_x - 0.5;
            if (Math::abs(offset_from_center) > 0.055) {
                double sgn = (offset_from_center > 0.0) ? 1.0 : -1.0;
                double zone_speed = (Math::abs(offset_from_center) - 0.055) * sgn * 32.0;
                target_armor_yaw += zone_speed * delta;
                is_spread_rotating = true;
            }
        }

        if (inp->is_action_pressed("ui_left")) {
            is_spread_rotating = true;
            target_armor_yaw -= delta * 5.8;
        } else if (inp->is_action_pressed("ui_right")) {
            is_spread_rotating = true;
            target_armor_yaw += delta * 5.8;
        }
    } else {
        target_armor_yaw = 0.0;
    }

    current_armor_yaw = Math::lerp(current_armor_yaw, target_armor_yaw, delta * 18.0);
    if (is_zoomed || Math::abs(current_armor_yaw) > 0.005) {
        active_anchor->set_rotation(Vector3(0.0f, (float)current_armor_yaw, 0.0f));
    }

    if (podium_turntable_ring != nullptr && podium_turntable_mat.is_valid()) {
        Vector3 tr = podium_turntable_ring->get_rotation();
        tr.y = (float)current_armor_yaw;
        podium_turntable_ring->set_rotation(tr);
        double target_glow = is_spread_rotating ? 2.8 : (is_zoomed ? 1.5 : 0.7);
        double target_alpha = is_spread_rotating ? 0.92 : (is_zoomed ? 0.55 : 0.30);
        podium_turntable_mat->set_emission_energy_multiplier((float)Math::lerp((double)podium_turntable_mat->get_emission_energy_multiplier(), target_glow, delta * 10.0));
        Color alb = podium_turntable_mat->get_albedo();
        alb.a = (float)Math::lerp((double)alb.a, target_alpha, delta * 10.0);
        podium_turntable_mat->set_albedo(alb);
    }

    if (hand_action == "next_mark" || (!is_zoomed && inp->is_action_just_pressed("ui_right"))) {
        _switch_podium_armor(1);
    }
}

void MainWorkspaceCpp::_switch_podium_armor(int step) {
    int total = (int)armor_anchors.size();
    if (total == 0) return;
    int next_idx = (current_armor_idx + step + total) % total;
    if (next_idx == current_armor_idx) return;

    Node3D *old_anchor = armor_anchors[current_armor_idx];
    Vector3 old_slot_pos = armor_slot_positions[current_armor_idx];
    Vector3 old_base_scale = base_armor_scales[current_armor_idx];
    float old_rot_y = (float)old_anchor->get_meta("slot_rot_y", 0.0);

    Ref<Tween> t_out = create_tween()->set_parallel(true)->set_trans(Tween::TRANS_CUBIC)->set_ease(Tween::EASE_IN_OUT);
    t_out->tween_property(old_anchor, "position", old_slot_pos, 0.45);
    t_out->tween_property(old_anchor, "scale", old_base_scale, 0.45);
    t_out->tween_property(old_anchor, "rotation", Vector3(0.0f, old_rot_y, 0.0f), 0.45);

    current_armor_idx = next_idx;
    target_zoom_mult = 1.0;
    current_zoom_mult = 1.0;
    target_armor_yaw = 0.0;
    current_armor_yaw = 0.0;
    _update_holo_button_for_armor(current_armor_idx);
    _move_armor_to_podium(current_armor_idx, false);

    _play_sfx("switch", 0.98, 1.03, 0.0, 0.80);
    switch_vfx_timer = 0.85;
    robot_nod_timer = 0.70;
}

void MainWorkspaceCpp::_move_armor_to_podium(int idx, bool instant) {
    if (idx < 0 || idx >= (int)armor_anchors.size()) return;
    Node3D *target_anchor = armor_anchors[idx];

    if (instant) {
        target_anchor->set_position(podium_pos);
        target_anchor->set_rotation(Vector3());
    } else {
        Ref<Tween> t_in = create_tween()->set_parallel(true)->set_trans(Tween::TRANS_BACK)->set_ease(Tween::EASE_OUT);
        t_in->tween_property(target_anchor, "position", podium_pos, 0.5);
        t_in->tween_property(target_anchor, "rotation", Vector3(), 0.4);
    }
}

void MainWorkspaceCpp::_begin_access_granted_sequence() {
    hub_state = GRANTED_WAIT;
    granted_wait_timer = 0.0;
    if (hand_cursor_2d != nullptr) hand_cursor_2d->set_visible(false);

    if (holo_btn_border_mat.is_valid() && holo_btn_panel_mat.is_valid()) {
        holo_btn_border_mat->set_emission_energy_multiplier(3.2f);
        holo_btn_panel_mat->set_emission_energy_multiplier(1.6f);
    }

    if (granted_player != nullptr && sfx_streams.has("access_granted")) {
        granted_player->set_stream(sfx_streams["access_granted"]);
        granted_player->set_volume_db(6.0f);
        granted_player->set_pitch_scale(1.0f);
        granted_player->play();
    } else {
        _start_reactor_sequence();
    }
}

void MainWorkspaceCpp::_process_granted_wait(double delta) {
    granted_wait_timer += delta;
    bool is_still_speaking = (granted_player != nullptr && granted_player->is_playing());
    if (!is_still_speaking || granted_wait_timer >= 4.0) {
        _start_reactor_sequence();
    }
}

void MainWorkspaceCpp::_cache_reactor_parts() {
    reactor_part_bases.clear();
    if (arc_reactor == nullptr) return;
    TypedArray<Node> children = arc_reactor->get_children();
    for (int i = 0; i < children.size(); i++) {
        Node3D *c3d = Object::cast_to<Node3D>(children[i]);
        if (c3d != nullptr) {
            reactor_part_bases.push_back({ c3d, c3d->get_position(), c3d->get_scale() });
        }
    }
}

void MainWorkspaceCpp::_reset_reactor_parts() {
    for (const auto &item : reactor_part_bases) {
        if (item.node != nullptr) {
            item.node->set_position(item.pos);
            item.node->set_scale(item.scale);
        }
    }
}

void MainWorkspaceCpp::_start_reactor_sequence() {
    hub_state = REACTOR_SEQUENCE;
    reactor_seq_timer = 0.0;
    _set_hub_bgm_active(false);
    _play_sfx("transition", 1.0, 1.0);

    if (holo_btn_root != nullptr) holo_btn_root->set_visible(false);
    if (hand_cursor_2d != nullptr) hand_cursor_2d->set_visible(false);

    if (video_stream_player != nullptr) {
        Color mod = video_stream_player->get_modulate();
        mod.a = 0.0f;
        video_stream_player->set_modulate(mod);
        video_stream_player->play();
    }
    if (ui_deep_work != nullptr) {
        ui_deep_work->set_visible(true);
        TypedArray<Node> children = ui_deep_work->get_children();
        for (int i = 0; i < children.size(); i++) {
            CanvasItem *ci = Object::cast_to<CanvasItem>(children[i]);
            if (ci != nullptr) {
                Color mod = ci->get_modulate();
                mod.a = 0.0f;
                ci->set_modulate(mod);
            }
        }
    }

    if (arc_reactor != nullptr) {
        _reset_reactor_parts();
        arc_reactor->set_visible(true);
        arc_reactor->set_position(Vector3(0.0f, 1.55f, 0.55f));
        arc_reactor->set_rotation_degrees(Vector3(90.0f, 0.0f, 0.0f));
        arc_reactor->set_scale(Vector3(0.12f, 0.12f, 0.12f));
    }
}

void MainWorkspaceCpp::_process_reactor_sequence(double delta) {
    reactor_seq_timer += delta;
    double t_norm = Math::clamp(reactor_seq_timer / 2.6, 0.0, 1.0);

    if (camera_pivot != nullptr) {
        camera_pivot->set_position(camera_pivot->get_position().lerp(Vector3(), (float)(delta * 5.0)));
    }
    if (camera_3d != nullptr) {
        camera_3d->set_position(camera_3d->get_position().lerp(Vector3(0.0f, 0.0f, 3.0f), (float)(delta * 5.0)));
    }

    if (reactor_seq_timer > 0.55) {
        if (lab_stage_node != nullptr) lab_stage_node->set_visible(false);
        if (armor_carousel != nullptr) armor_carousel->set_visible(false);
        if (imported_robot_anchor != nullptr) imported_robot_anchor->set_visible(false);
    }

    if (arc_reactor != nullptr) {
        arc_reactor->set_position(arc_reactor->get_position().lerp(Vector3(0.0f, 0.0f, 0.4f), (float)(delta * 6.0)));
        double burst_ease = UtilityFunctions::ease(t_norm, 0.42);
        float target_scale = (float)Math::lerp(0.12, 5.2, burst_ease);
        arc_reactor->set_scale(Vector3(target_scale, target_scale, target_scale));
        arc_reactor->rotate_y((float)(delta * (2.5 + reactor_seq_timer * 7.5)));

        float explode_amount = (float)(Math::sin(Math::min(t_norm * 1.25, 1.0) * Math_PI) * 0.35);
        for (const auto &item : reactor_part_bases) {
            if (item.node != nullptr) {
                item.node->set_position(item.pos + item.pos.normalized() * explode_amount + Vector3(0.0f, explode_amount * 0.6f, 0.0f));
            }
        }
    }

    if (reactor_seq_timer >= 1.5 && ui_deep_work != nullptr) {
        float fade_t = (float)Math::clamp((reactor_seq_timer - 1.5) / 1.1, 0.0, 1.0);
        TypedArray<Node> children = ui_deep_work->get_children();
        for (int i = 0; i < children.size(); i++) {
            CanvasItem *ci = Object::cast_to<CanvasItem>(children[i]);
            if (ci != nullptr) {
                Color mod = ci->get_modulate();
                mod.a = fade_t;
                ci->set_modulate(mod);
            }
        }
    }

    if (reactor_seq_timer >= 2.6) {
        _enter_deep_work_2d();
    }
}

void MainWorkspaceCpp::_enter_deep_work_2d() {
    hub_state = DEEP_WORK;
    _sync_mode_to_python();
    hovered_buttons_state.clear();
    if (arc_reactor != nullptr) {
        arc_reactor->set_visible(false);
        _reset_reactor_parts();
    }
    if (hub_3d != nullptr) hub_3d->set_visible(false);
    if (ui_hub_3d != nullptr) ui_hub_3d->set_visible(false);
    if (ui_deep_work != nullptr) {
        ui_deep_work->set_visible(true);
        TypedArray<Node> children = ui_deep_work->get_children();
        for (int i = 0; i < children.size(); i++) {
            CanvasItem *ci = Object::cast_to<CanvasItem>(children[i]);
            if (ci != nullptr) {
                Color mod = ci->get_modulate();
                mod.a = 1.0f;
                ci->set_modulate(mod);
            }
        }
    }
    _apply_deepwork_visual_polish();
    if (hand_cursor_2d != nullptr) hand_cursor_2d->set_visible(true);
    if (video_stream_player != nullptr && !video_stream_player->is_playing()) {
        video_stream_player->play();
    }
    call_deferred("_fix_deepwork_center_alignment");
}

void MainWorkspaceCpp::_return_to_hall_of_armor() {
    hub_state = HALL_OF_ARMOR;
    _play_sfx("transition", 0.94, 0.98);
    _set_hub_bgm_active(true);
    _sync_mode_to_python();
    target_zoom_mult = 1.0;
    current_zoom_mult = 1.0;
    target_armor_yaw = 0.0;
    current_armor_yaw = 0.0;
    if (hand_cursor_2d != nullptr) hand_cursor_2d->set_visible(false);
    if (custom_time_panel != nullptr) custom_time_panel->set_visible(false);
    if (music_panel != nullptr) music_panel->set_visible(false);
    if (ui_deep_work != nullptr) ui_deep_work->set_visible(false);
    if (ui_hub_3d != nullptr) ui_hub_3d->set_visible(false);
    if (arc_reactor != nullptr) {
        arc_reactor->set_visible(false);
        _reset_reactor_parts();
    }
    if (hub_3d != nullptr) hub_3d->set_visible(true);
    if (lab_stage_node != nullptr) lab_stage_node->set_visible(true);
    if (imported_robot_anchor != nullptr) imported_robot_anchor->set_visible(true);
    if (armor_carousel != nullptr) {
        armor_carousel->set_visible(true);
        Vector3 cp = armor_carousel->get_position();
        cp.z = 0.0f;
        armor_carousel->set_position(cp);
    }
    if (camera_pivot != nullptr) camera_pivot->set_position(Vector3(0.0f, 1.25f, 0.0f));
    if (camera_3d != nullptr) camera_3d->set_position(Vector3(0.0f, 0.25f, 4.4f));
}

void MainWorkspaceCpp::_setup_hub_audio_system() {
    hub_bgm_player = memnew(AudioStreamPlayer);
    hub_bgm_player->set_name("HubBGMPlayer");
    hub_bgm_player->set_volume_db((float)HUB_BGM_NORMAL_DB);
    add_child(hub_bgm_player);

    granted_player = memnew(AudioStreamPlayer);
    granted_player->set_name("GrantedVoicePlayer");
    granted_player->set_volume_db(6.0f);
    add_child(granted_player);

    for (int i = 0; i < 6; i++) {
        AudioStreamPlayer *p = memnew(AudioStreamPlayer);
        p->set_name(vformat("HubSFX_%d", i));
        p->set_volume_db(0.0f);
        add_child(p);
        sfx_pool.push_back(p);
    }

    const char *keys[7] = { "theme", "switch", "zoom", "zoomout", "access_denied", "access_granted", "transition" };
    const char *paths[7] = {
        "res://assets/audio/sfx/theme.mp3",
        "res://assets/audio/sfx/switch.mp3",
        "res://assets/audio/sfx/zoom.mp3",
        "res://assets/audio/sfx/zoomout.mp3",
        "res://assets/audio/sfx/access_denied.mp3",
        "res://assets/audio/sfx/access_granted.mp3",
        "res://assets/audio/sfx/transition.mp3"
    };

    ResourceLoader *rl = ResourceLoader::get_singleton();
    for (int i = 0; i < 7; i++) {
        if (rl->exists(paths[i])) {
            sfx_streams[keys[i]] = rl->load(paths[i]);
        }
    }

    if (sfx_streams.has("theme")) {
        Ref<AudioStream> theme_stream = sfx_streams["theme"];
        AudioStreamMP3 *mp3 = Object::cast_to<AudioStreamMP3>(theme_stream.ptr());
        if (mp3 != nullptr) {
            mp3->set_loop(true);
        }
        hub_bgm_player->set_stream(theme_stream);
        hub_bgm_player->connect("finished", Callable(this, "_on_hub_bgm_finished"));
    }
}

void MainWorkspaceCpp::_on_hub_bgm_finished() {
    if (hub_state == HALL_OF_ARMOR && hub_bgm_player != nullptr) {
        hub_bgm_player->play();
    }
}

double MainWorkspaceCpp::_get_sfx_base_db(const String &sfx_key) const {
    if (sfx_key == "zoomout") return -9.5;
    if (sfx_key == "zoom") return -3.0;
    if (sfx_key == "switch") return -2.5;
    if (sfx_key == "access_granted") return 6.0;
    return 0.0;
}

void MainWorkspaceCpp::_play_sfx(const String &sfx_key, double pitch_min, double pitch_max, double start_offset, double max_duration) {
    if (!sfx_streams.has(sfx_key) || sfx_pool.empty()) return;
    AudioStreamPlayer *player = sfx_pool[sfx_pool_idx];
    sfx_pool_idx = (sfx_pool_idx + 1) % (int)sfx_pool.size();

    int token = (int)player->get_meta("play_token", 0) + 1;
    player->set_meta("play_token", token);

    player->stop();
    player->set_stream(sfx_streams[sfx_key]);
    player->set_volume_db((float)_get_sfx_base_db(sfx_key));
    player->set_pitch_scale((float)(UtilityFunctions::randf() * (pitch_max - pitch_min) + pitch_min));
    player->play((float)start_offset);

    if (max_duration > 0.0) {
        Ref<Tween> tw = create_tween();
        tw->tween_interval(max_duration);
        tw->tween_property(player, "volume_db", -50.0f, 0.12);
        tw->tween_callback(Callable(this, "_stop_sfx_token").bind(player, token));
    }
}

void MainWorkspaceCpp::_stop_sfx_token(AudioStreamPlayer *player, int token) {
    if (player != nullptr && (int)player->get_meta("play_token", 0) == token) {
        player->stop();
    }
}

void MainWorkspaceCpp::_set_hub_bgm_active(bool active) {
    if (hub_bgm_player == nullptr || hub_bgm_player->get_stream().is_null()) return;
    if (active) {
        if (!hub_bgm_player->is_playing()) {
            hub_bgm_player->set_volume_db((float)HUB_BGM_NORMAL_DB);
            hub_bgm_player->play();
        }
    } else {
        if (hub_bgm_player->is_playing()) {
            hub_bgm_player->stop();
        }
    }
}

void MainWorkspaceCpp::_update_hub_audio_ducking(double delta) {
    if (hub_bgm_player == nullptr || !hub_bgm_player->is_playing()) return;
    bool any_sfx_playing = (granted_player != nullptr && granted_player->is_playing());
    if (!any_sfx_playing) {
        for (AudioStreamPlayer *p : sfx_pool) {
            if (p != nullptr && p->is_playing()) {
                any_sfx_playing = true;
                break;
            }
        }
    }

    double target_db = any_sfx_playing ? HUB_BGM_DUCKED_DB : HUB_BGM_NORMAL_DB;
    double lerp_spd = any_sfx_playing ? 18.0 : 5.0;
    hub_bgm_player->set_volume_db((float)Math::lerp((double)hub_bgm_player->get_volume_db(), target_db, delta * lerp_spd));
}

void MainWorkspaceCpp::_update_realtime_wave_visualizer(double delta) {
    if (current_playing_index == -1 || audio_player == nullptr || !audio_player->is_playing()) return;

    wave_timer += delta * 14.0;
    double energy = 0.0;

    if (spectrum_analyzer.is_valid()) {
        Vector2 magnitude = spectrum_analyzer->get_magnitude_for_frequency_range(20.0f, 4000.0f);
        energy = (double)magnitude.length() * 120.0;
    }

    const char *bar_chars[7] = { " ", "▂", "▃", "▅", "▆", "▇", "█" };
    String wave_text = "";

    for (int i = 0; i < 7; i++) {
        int sample = Math::clamp((int)((energy * 1.2) + Math::sin(wave_timer + (double)i * 0.9) * 2.5 + 2.5), 0, 6);
        wave_text += String::utf8(bar_chars[sample]);
    }

    if (current_playing_index >= 0 && current_playing_index < (int)card_data_list.size()) {
        Label *active_wave_label = card_data_list[current_playing_index].wave;
        if (active_wave_label != nullptr) {
            active_wave_label->set_text(wave_text);
            active_wave_label->set_modulate(Color(0.78f, 0.35f, 1.0f, 1.0f));
        }
    }
}

void MainWorkspaceCpp::_setup_manual_track_cards() {
    card_data_list.clear();
    if (track_container == nullptr) return;

    TypedArray<Node> children = track_container->get_children();
    for (int i = 0; i < children.size(); i++) {
        Control *card = Object::cast_to<Control>(children[i]);
        if (card == nullptr) continue;
        Control *play_btn = Object::cast_to<Control>(card->get_node_or_null("HBoxContainer/PlayBtn"));
        Label *overlay = Object::cast_to<Label>(card->get_node_or_null("HBoxContainer/CoverBox/OverlayPlay"));
        Label *wave = Object::cast_to<Label>(card->get_node_or_null("HBoxContainer/InfoVBox/WaveLbl"));
        Ref<AudioStream> stream_res;
        if (i < track_streams.size()) {
            stream_res = track_streams[i];
        }

        if (play_btn != nullptr && stream_res.is_valid()) {
            Callable cb = Callable(this, "_on_track_clicked").bind(i);
            if (!play_btn->is_connected("pressed", cb)) {
                play_btn->connect("pressed", cb);
            }
        }

        card_data_list.push_back({ card, play_btn, overlay, wave, stream_res });
    }
}

void MainWorkspaceCpp::_on_track_clicked(int index) {
    if (index < 0 || index >= (int)card_data_list.size()) return;
    Ref<AudioStream> stream = card_data_list[index].stream;
    if (audio_player == nullptr || stream.is_null()) return;

    if (current_playing_index == index && audio_player->is_playing()) {
        audio_player->stop();
        current_playing_index = -1;
    } else {
        audio_player->set_stream(stream);
        audio_player->play();
        current_playing_index = index;
    }

    _update_manual_card_styles();
}

void MainWorkspaceCpp::_update_manual_card_styles() {
    for (size_t i = 0; i < card_data_list.size(); i++) {
        const auto &data = card_data_list[i];
        bool is_playing = ((int)i == current_playing_index && audio_player != nullptr && audio_player->is_playing());

        if (data.card != nullptr) {
            Ref<StyleBoxFlat> style_box;
            style_box.instantiate();
            style_box->set_corner_radius_all(8);
            if (is_playing) {
                style_box->set_bg_color(Color(0.58f, 0.16f, 0.92f, 0.28f));
                style_box->set_border_color(Color(0.78f, 0.32f, 1.0f, 1.0f));
                style_box->set_border_width_all(2);
            } else {
                style_box->set_bg_color(Color(0.1f, 0.1f, 0.15f, 0.5f));
                style_box->set_border_width_all(0);
            }
            data.card->add_theme_stylebox_override("panel", style_box);
        }

        if (data.overlay != nullptr) {
            data.overlay->set_text(is_playing ? String::utf8(" 🎧 ") : String::utf8(" ▶ "));
        }
        if (data.play_btn != nullptr) {
            Button *b = Object::cast_to<Button>(data.play_btn);
            if (b != nullptr) {
                b->set_text(is_playing ? String::utf8(" ⏸ ") : String::utf8(" ▶ "));
            }
            data.play_btn->set_modulate(is_playing ? Color(0.82f, 0.38f, 1.0f, 1.0f) : Color(1.0f, 1.0f, 1.0f, 1.0f));
        }
        if (data.wave != nullptr && !is_playing) {
            data.wave->set_text(String::utf8(" ▂▃▅▆▇"));
            data.wave->set_modulate(Color(0.4f, 0.4f, 0.4f, 0.5f));
        }
    }
}

void MainWorkspaceCpp::_on_volume_changed(double value) {
    if (audio_player == nullptr) return;
    if (value > 0.01) {
        audio_player->set_volume_db((float)UtilityFunctions::linear_to_db(value));
    } else {
        audio_player->set_volume_db(-80.0f);
    }
}

void MainWorkspaceCpp::_toggle_music_panel() {
    if (music_panel != nullptr) {
        music_panel->set_visible(!music_panel->is_visible());
    }
}

void MainWorkspaceCpp::_process_tumbler_drag(RichTextLabel *tumbler, int max_val, const String &type) {
    if (tumbler == nullptr) return;
    Rect2 rect = Rect2(tumbler->get_global_position(), tumbler->get_size()).grow(20.0f);
    if (rect.has_point(current_cursor_pos)) {
        float local_y = current_cursor_pos.y - tumbler->get_global_position().y;
        double percentage = Math::clamp((double)(local_y / tumbler->get_size().y), 0.0, 1.0);
        int val = (int)Math::round(percentage * (double)max_val);
        if (type == "h" && custom_h != val) {
            custom_h = val;
            _update_tumbler_visual(tumbler, val, max_val);
            _play_ui_sfx(ui_tick_wav, 0.94, 0.99, -2.5);
        } else if (type == "m" && custom_m != val) {
            custom_m = val;
            _update_tumbler_visual(tumbler, val, max_val);
            _play_ui_sfx(ui_tick_wav, 1.00, 1.05, -2.5);
        } else if (type == "s" && custom_s != val) {
            custom_s = val;
            _update_tumbler_visual(tumbler, val, max_val);
            _play_ui_sfx(ui_tick_wav, 1.06, 1.12, -2.5);
        }
    }
}

void MainWorkspaceCpp::_update_tumbler_visual(RichTextLabel *tumbler, int current_val, int max_val) {
    if (tumbler == nullptr) return;
    String text = "[center]";
    for (int i = -2; i <= 2; i++) {
        int v = current_val + i;
        if (v < 0) v = max_val + 1 + v;
        else if (v > max_val) v = v - max_val - 1;
        String s = vformat("%02d", v);
        if (i == -2 || i == 2) text += vformat("[color=#33ffffff]%s[/color]\n", s);
        else if (i == -1 || i == 1) text += vformat("[color=#77ffffff]%s[/color]\n", s);
        else text += vformat("[font_size=62][color=#d678ff]%s[/color][/font_size]\n", s);
    }
    text += "[/center]";
    tumbler->set_text(text);
}

void MainWorkspaceCpp::_on_settings_clicked() {
    if (custom_time_panel != nullptr) {
        custom_time_panel->set_visible(!custom_time_panel->is_visible());
    }
}

void MainWorkspaceCpp::_on_ok_clicked() {
    if (custom_time_panel != nullptr) custom_time_panel->set_visible(false);
    if (custom_h == 0 && custom_m == 0 && custom_s == 0) custom_m = 1;
    total_time = (custom_h * 3600.0) + (custom_m * 60.0) + (double)custom_s;
    time_left = total_time;
    current_mode = "custom";
    is_timer_running = false;
    _update_status("CUSTOM TIME SET");
    _update_timer_display();
    _update_start_button_text("start");
}

void MainWorkspaceCpp::_next_background() {
    if (background_paths.is_empty() || video_stream_player == nullptr || is_switching_bg) return;
    is_switching_bg = true;
    current_bg_index = (current_bg_index + 1) % background_paths.size();
    Ref<VideoStream> stream = ResourceLoader::get_singleton()->load(background_paths[current_bg_index]);
    if (stream.is_valid()) {
        Ref<Tween> tween = create_tween();
        tween->tween_property(video_stream_player, "modulate:a", 0.0f, 0.15);
        tween->tween_callback(Callable(this, "_apply_new_bg_stream").bind(stream));
        tween->tween_property(video_stream_player, "modulate:a", 1.0f, 0.20);
        tween->tween_callback(Callable(this, "_finish_bg_switch"));
    } else {
        is_switching_bg = false;
    }
}

void MainWorkspaceCpp::_apply_new_bg_stream(const Ref<VideoStream> &stream) {
    if (video_stream_player != nullptr) {
        video_stream_player->set_stream(stream);
        video_stream_player->play();
    }
}

void MainWorkspaceCpp::_finish_bg_switch() {
    is_switching_bg = false;
}

void MainWorkspaceCpp::_process_button_hover_and_click(Control *btn, bool is_clicked, const std::function<void()> &click_action) {
    if (btn == nullptr || !btn->is_visible()) return;
    if (btn->get_size() != Vector2()) {
        btn->set_pivot_offset(btn->get_size() * 0.5f);
    }

    uint64_t btn_id = btn->get_instance_id();
    bool was_hovered = (bool)hovered_buttons_state.get(btn_id, false);
    Vector2 btn_center = btn->get_global_position() + (btn->get_size() * 0.5f);
    bool is_hovered = current_cursor_pos.distance_to(btn_center) < (float)click_radius_pixels;

    if (is_hovered) {
        btn->set_scale(btn->get_scale().lerp(Vector2(1.15f, 1.15f), 0.2f));
        if (!was_hovered) {
            _play_ui_sfx(ui_hover_wav, 0.98, 1.04, -5.5);
            if (btn == music_btn || btn == settings_btn) {
                _style_control_with_purple_border(btn, true);
            }
        }
        if (is_clicked) {
            _play_ui_sfx(ui_click_wav, 0.98, 1.03, -3.5);
            _animate_click_effect(btn);
            click_action();
        }
    } else {
        btn->set_scale(btn->get_scale().lerp(Vector2(1.0f, 1.0f), 0.2f));
        if (was_hovered && (btn == music_btn || btn == settings_btn)) {
            _style_control_with_purple_border(btn, false);
        }
    }

    hovered_buttons_state[btn_id] = is_hovered;
}

void MainWorkspaceCpp::_animate_click_effect(Control *btn) {
    Ref<Tween> tween = btn->create_tween();
    tween->tween_property(btn, "scale", Vector2(1.3f, 1.3f), 0.08);
    tween->tween_property(btn, "scale", Vector2(1.0f, 1.0f), 0.08);
}

void MainWorkspaceCpp::_select_mode(const String &mode) {
    current_mode = mode;
    is_timer_running = false;
    if (mode == "pomo") {
        total_time = 25.0 * 60.0;
        _update_status("STAY FOCUSED");
    } else if (mode == "short") {
        total_time = 5.0 * 60.0;
        _update_status("SHORT BREAK");
    } else if (mode == "long") {
        total_time = 15.0 * 60.0;
        _update_status("LONG BREAK");
    } else if (mode == "custom") {
        _update_status("CUSTOM FOCUS");
    }
    time_left = total_time;
    _update_timer_display();
    _update_start_button_text("start");
}

void MainWorkspaceCpp::_on_start_clicked() {
    is_timer_running = !is_timer_running;
    if (is_timer_running) {
        _update_start_button_text("pause");
        _update_status("DEEP WORKING...");
    } else {
        _update_start_button_text("start");
        _update_status("PAUSED");
    }
}

void MainWorkspaceCpp::_on_reset_clicked() {
    _select_mode(current_mode);
}

void MainWorkspaceCpp::_update_timer_display() {
    if (timer_label != nullptr) {
        int total_sec_int = (int)time_left;
        int mins = total_sec_int / 60;
        int secs = total_sec_int % 60;
        if (total_sec_int >= 3600) {
            int hrs = total_sec_int / 3600;
            mins = (total_sec_int % 3600) / 60;
            timer_label->set_text(vformat("%02d:%02d:%02d", hrs, mins, secs));
        } else {
            timer_label->set_text(vformat("%02d:%02d", mins, secs));
        }
    }
    if (timer_ring != nullptr) {
        timer_ring->set_max(total_time);
        timer_ring->set_value(time_left);
        _update_timer_ring_color();
    }
    _fix_deepwork_center_alignment();
}

void MainWorkspaceCpp::_update_start_button_text(const String &txt) {
    if (start_btn != nullptr) {
        Label *lbl = Object::cast_to<Label>(start_btn->get_node_or_null("Label"));
        if (lbl != nullptr) lbl->set_text(txt);
    }
}

void MainWorkspaceCpp::_update_status(const String &msg) {
    if (status_label != nullptr) {
        status_label->set_text(msg);
        _fix_deepwork_center_alignment();
    }
}
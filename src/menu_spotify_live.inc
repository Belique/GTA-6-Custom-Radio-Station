static std::string preflight_spotify_option(const std::string &key, const std::string &value) {
    if (key != "spotify" && key != "apple_music") return {};
    const bool is_apple = key == "apple_music";
    const int station = is_apple ? g_apple_station : g_spotify_station;
    const int other_missing = (is_apple ? g_spotify_station : g_apple_station) < 0 ? 1 : 0;
    const char *label = is_apple ? "Apple Music" : "Spotify";
    if (value == "1" && station < 0 && g_engine.station_count() >= fm::RadioEngine::kMaxStations - other_missing - (g_has_local ? 0 : 1))
        return std::string("No room for ") + label + ". Remove an unused source and restart the game.";
    if (value == "0" && station >= 0 && !g_engine.station_off(station) &&
        g_engine.visible_count()==1 && !g_has_local && g_engine.station_count()>=fm::RadioEngine::kMaxStations)
        return std::string("Add another music source before turning off ") + label + ".";
    return {};
}

static void apply_spotify_option(const std::string &key) {
    if (key=="spotify_player" || key=="spotify_launch") {
        fm::spotify_set_preferences(g_cfg.spotify_player, g_cfg.spotify_launch);
        return;
    }
    if (key=="apple_music_player" || key=="apple_music_launch") {
        fm::spotify_set_apple_preferences(g_cfg.apple_music_player, g_cfg.apple_music_launch);
        return;
    }
    if (key!="spotify" && key!="apple_music") return;
    const bool is_apple = key == "apple_music";
    const bool enabled = is_apple ? g_cfg.apple_music : g_cfg.spotify;
    int &station = is_apple ? g_apple_station : g_spotify_station;
    const int old = g_engine.station_index();
    // Preflight and append run on the same tick; no other thread can allocate source slots.
    if (enabled && station < 0)
        station = g_engine.add_station({is_apple ? L"Apple Music" : L"Spotify", "", false, is_apple ? 2 : 1});
    if (!enabled && station >= 0 && !g_engine.station_off(station) &&
        g_engine.visible_count()==1 && !g_has_local)
        g_has_local = g_engine.add_station({L"Local Music",""}) >= 0;
    if (station >= 0) source_ids[station] = is_apple ? "apple" : "spotify";
    g_engine.set_station_off(station, !enabled);
    fm::spotify_set_available(g_cfg.spotify, g_cfg.apple_music);
    if (old != g_engine.station_index()) {
        remember_source();
        g_source_ms = GetTickCount64();
        if (g_cfg.now_playing && !g_user_paused) {
            g_np_src_ms = g_source_ms;
            g_np_src_seq = g_engine.now_playing_seq();
        }
    }
}

static std::string preflight_spotify_option(const std::string &key, const std::string &value) {
    if (key == "tidal") {
        if (value == "1" && g_cfg.hide_uninstalled && !fm::streaming_app_installed(3))
            return "TIDAL is not installed, so its source stays hidden.";
        if (value == "1" && g_tidal_station < 0 && g_engine.station_count() >= fm::RadioEngine::kMaxStations - (g_has_local ? 0 : 1))
            return "No room for TIDAL. Remove an unused source and restart the game.";
        if (value == "0" && g_tidal_station >= 0 && !g_engine.station_off(g_tidal_station) &&
            g_engine.visible_count()==1 && !g_has_local && g_engine.station_count()>=fm::RadioEngine::kMaxStations)
            return "Add another music source before turning off TIDAL.";
        return {};
    }
    if (key != "spotify") return {};
    if (value == "1" && g_cfg.hide_uninstalled && !fm::streaming_app_installed(1))
        return "Spotify is not installed, so its source stays hidden.";
    if (value == "1" && g_spotify_station < 0 && g_engine.station_count() >= fm::RadioEngine::kMaxStations - (g_has_local ? 0 : 1))
        return "No room for Spotify. Remove an unused source and restart the game.";
    if (value == "0" && g_spotify_station >= 0 && !g_engine.station_off(g_spotify_station) &&
        g_engine.visible_count()==1 && !g_has_local && g_engine.station_count()>=fm::RadioEngine::kMaxStations)
        return "Add another music source before turning off Spotify.";
    return {};
}

static void apply_spotify_option(const std::string &key) {
    if (key=="spotify_player" || key=="spotify_launch") {
        fm::spotify_set_preferences(g_cfg.spotify_player, g_cfg.spotify_launch);
        return;
    }
    if (key=="tidal_launch") {
        fm::spotify_set_tidal_launch(g_cfg.tidal_launch);
        return;
    }
    if (key=="tidal") {
        const int old = g_engine.station_index();
        // Preflight and append run on the same tick; no other thread can allocate source slots.
        if (g_cfg.tidal && g_tidal_station < 0)
            g_tidal_station = g_engine.add_station({L"TIDAL","",false,3});
        if (!g_cfg.tidal && g_tidal_station >= 0 && !g_engine.station_off(g_tidal_station) &&
            g_engine.visible_count()==1 && !g_has_local)
            g_has_local = g_engine.add_station({L"Local Music",""}) >= 0;
        if (g_tidal_station >= 0) source_ids[g_tidal_station]="tidal";
        g_engine.set_station_off(g_tidal_station, !g_cfg.tidal);
        fm::spotify_set_available(g_cfg.spotify, g_cfg.apple_music, g_cfg.tidal);
        if (old != g_engine.station_index()) {
            remember_source();
            g_source_ms = GetTickCount64();
            if (g_cfg.now_playing && !g_user_paused) {
                g_np_src_ms = g_source_ms;
                g_np_src_seq = g_engine.now_playing_seq();
            }
        }
        return;
    }
    if (key!="spotify") return;
    const int old = g_engine.station_index();
    // Preflight and append run on the same tick; no other thread can allocate source slots.
    if (g_cfg.spotify && g_spotify_station < 0)
        g_spotify_station = g_engine.add_station({L"Spotify","",false,1});
    if (!g_cfg.spotify && g_spotify_station >= 0 && !g_engine.station_off(g_spotify_station) &&
        g_engine.visible_count()==1 && !g_has_local)
        g_has_local = g_engine.add_station({L"Local Music",""}) >= 0;
    if (g_spotify_station >= 0) source_ids[g_spotify_station]="spotify";
    g_engine.set_station_off(g_spotify_station, !g_cfg.spotify);
    fm::spotify_set_available(g_cfg.spotify, g_cfg.apple_music, g_cfg.tidal);
    if (old != g_engine.station_index()) {
        remember_source();
        g_source_ms = GetTickCount64();
        if (g_cfg.now_playing && !g_user_paused) {
            g_np_src_ms = g_source_ms;
            g_np_src_seq = g_engine.now_playing_seq();
        }
    }
}

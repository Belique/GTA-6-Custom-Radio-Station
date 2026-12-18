static int check_spotify_live(const fs::path &root) {
    // These menu actions run against an idle engine only; no media controller, helper or capture starts.
    // The installed-app probe is stubbed so the checks run the same on every machine.
    auto apps_installed = [](int) { return true; };
    auto apps_missing = [](int) { return false; };
    fm::set_app_installed_probe(apps_installed);
    g_engine.stop();
    g_engine.start(&logf, {{L"Spotify", "", false, 1}}, {}, false, 35, 0);
    g_has_local = false;
    g_spotify_station = 0;
    g_apple_station = -1;
    g_user_paused = true;
    put(root/L"radio.ini", "spotify=1\r\nspotify_player=app\r\nspotify_launch=0\r\nforeign=keep\r\n");
    g_cfg = load_config((root/L"radio.ini").wstring());
    auto save = [](const char *key, const char *old, const char *next) {
        return save_option(*fm::menu::field(key), old, next);
    };
    REQUIRE(save("spotify","1","0").empty());
    REQUIRE(!g_cfg.spotify && g_engine.visible_count()==1 && g_engine.station_off(0));
    REQUIRE(g_has_local && g_engine.station_count()==2 && g_engine.station_index()==1);
    REQUIRE(g_engine.station_name(1)==L"Local Music" && g_saved_source=="Local Music" && g_user_paused);
    fm::set_app_installed_probe(apps_missing);
    REQUIRE(save("spotify","0","1")=="Spotify is not installed, so its source stays hidden." && !g_cfg.spotify);
    fm::set_app_installed_probe(apps_installed);
    for (int i=0;i<3;++i) {
        REQUIRE(save("spotify","0","1").empty());
        REQUIRE(g_spotify_station==0 && g_engine.station_count()==2 && !g_engine.station_off(0) && g_engine.station_index()==1);
        REQUIRE(save("spotify","1","0").empty());
    }
    REQUIRE(save("spotify_player","app","browser").empty());
    REQUIRE(save("spotify_launch","0","1").empty());
    REQUIRE(g_cfg.spotify_player=="browser" && g_cfg.spotify_launch && get(root/L"radio.ini").find("foreign=keep")!=std::string::npos);

    g_engine.stop();
    g_engine.start(&logf, {{L"Local Music",""}, {L"Spotify","plex:spotify",true}}, {}, false, 35, 0);
    g_has_local = true;
    g_spotify_station = -1;
    REQUIRE(save("spotify","0","1").empty());
    REQUIRE(g_spotify_station==2 && g_engine.visible_count()==3); // don't adopt a same-name Plex slot
    REQUIRE(save("spotify","1","0").empty() && !g_engine.station_off(1));
    // TIDAL applies live the same way: the toggle updates the config, adds and removes its own
    // station, and keeps the slot across repeated edits.
    REQUIRE(save("tidal","1","0").empty() && !g_cfg.tidal);
    REQUIRE(save("tidal","0","1").empty() && g_tidal_station==3 && g_cfg.tidal);
    REQUIRE(save("tidal","1","0").empty() && g_tidal_station==3 && g_engine.station_off(3));
    g_engine.stop();
    std::vector<fm::Station> crowded(fm::RadioEngine::kMaxLibraryStations,{L"Library","plex:x",true});
    crowded[0]={L"Local Music",""};
    g_engine.start(&logf,std::move(crowded),{},false,35,0);
    g_has_local=true; g_spotify_station=-1; g_apple_station=-1; g_tidal_station=-1; g_metrolist_station=-1;
    REQUIRE(!can_add_nonlocal_source());
    REQUIRE(save("spotify","0","1").empty() && g_cfg.spotify);
    REQUIRE(g_spotify_station==fm::RadioEngine::kMaxLibraryStations && !can_add_nonlocal_source());
    REQUIRE(save("apple_music","0","1").empty() && g_cfg.apple_music);
    REQUIRE(g_apple_station==fm::RadioEngine::kMaxLibraryStations+1 && !can_add_nonlocal_source());
    REQUIRE(save("apple_music_player","auto","window").empty() && g_cfg.apple_music_player=="window");
    REQUIRE(save("apple_music_launch","1","0").empty() && !g_cfg.apple_music_launch);
    REQUIRE(save("apple_music","1","0").empty() && g_engine.station_off(g_apple_station));
    REQUIRE(save("spotify","1","0").empty() && g_engine.visible_count()==fm::RadioEngine::kMaxLibraryStations);
    g_tidal_station=-1; // the crowded engine replaced the earlier one
    // TIDAL has a slot of its own too, so a full library still leaves room for it.
    REQUIRE(save("tidal","0","1").empty() && g_cfg.tidal && g_tidal_station==fm::RadioEngine::kMaxLibraryStations+2);
    // So does Metrolist; its launch switch applies without touching the slot.
    REQUIRE(save("metrolist","1","0").empty() && !g_cfg.metrolist && g_metrolist_station<0);
    REQUIRE(save("metrolist","0","1").empty() && g_cfg.metrolist && g_metrolist_station==fm::RadioEngine::kMaxLibraryStations+3);
    REQUIRE(g_engine.station_name(g_metrolist_station)==L"Metrolist" && source_ids[g_metrolist_station]=="metrolist");
    REQUIRE(save("metrolist_launch","1","0").empty() && !g_cfg.metrolist_launch);
    REQUIRE(save("metrolist","1","0").empty() && g_engine.station_off(g_metrolist_station));
    fm::set_app_installed_probe(apps_missing);
    REQUIRE(save("metrolist","0","1")=="Metrolist is not installed, so its source stays hidden." && !g_cfg.metrolist);
    fm::set_app_installed_probe(apps_installed);
    fm::SpotifySelection selection;
    selection.preferences("app",false);
    auto a=selection.select(1);
    REQUIRE(fm::SpotifySelection::player(a)=="app" && !fm::SpotifySelection::launch(a));
    selection.preferences("browser",true);
    REQUIRE(selection.select(1)==a); // the existing session and its launch decision stay put
    selection.select(0);
    auto b=selection.select(1);
    REQUIRE(b!=a && fm::SpotifySelection::player(b)=="browser" && fm::SpotifySelection::launch(b));
    selection.apple_preferences("window",false);
    auto c=selection.select(2);
    REQUIRE(fm::SpotifySelection::target(c)==2 && fm::SpotifySelection::player(c)=="window" && !fm::SpotifySelection::launch(c));
    selection.metrolist_preferences("app",true);
    auto d=selection.select(4);
    REQUIRE(d!=c && fm::SpotifySelection::target(d)==4 && fm::SpotifySelection::player(d)=="app" && fm::SpotifySelection::launch(d));
    REQUIRE((d & 3u)==0 && fm::SpotifySelection::should_launch(d,true,false));   // "no player" to the Linux bridge
    REQUIRE(fm::SpotifySelection::target(selection.select(3))==3 && fm::SpotifySelection::target(selection.select(0))==0);
    std::cout << "PASS: Spotify, Apple Music, TIDAL and Metrolist toggles, stable slots, fallback, capacity, installed-app gating, and next-selection preferences (offline).\n";
    return 0;
}

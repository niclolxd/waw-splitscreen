// Mistakes in the game's own scripts, put right while it reads them. Its files stay as they are; the new text takes the room of the old.
#pragma once
// from the first "from" up to and including the next "to" behind it; most: how far that may be
// A script that needs more room gets a copy with some (scripts_repair): there what is put in may be longer than what goes.
char* g_roomy = nullptr;
constexpr size_t kRoomy = 1 << 20;
bool script_swap(char* text, const char* from, const char* to, size_t most, const char* now) {
  char* a = strstr(text, from);
  char* b = a ? strstr(a, to) : nullptr;
  if (!b) return false;
  size_t room = size_t(b - a) + strlen(to);
  const size_t n = strlen(now);
  if (room > most) return false;
  if (n > room && g_roomy && a >= g_roomy && a < g_roomy + kRoomy && size_t(a - g_roomy) + strlen(a) + n < kRoomy) memmove(a + n, a + room, strlen(a + room) + 1), room = n;
  if (n > room) return false;
  memcpy(a, now, n);
  for (size_t i = n; i < room; i++)
    if (a[i] != '\r' && a[i] != '\n') a[i] = ' ';
  return true;
}
// Every "from" between two places of such a copy.
int script_every(char* text, const char* start, const char* end, const char* from, const char* now) {
  int n = 0;
  for (char* a = strstr(text, start); a && (a = strstr(a, from)) && a < strstr(text, end); a += strlen(now)) n += script_swap(a, from, from, 200, now);
  return n;
}
bool match_for_two();  // wawss.cpp
extern "C" int g_splitMission;
char* scripts_repair(char* text) {  // gives the text the game is to take
  if (!text) return text;
#ifdef WAWSS_TEST
  if (const char* where = getenv("WAWSS_START"); where && strstr(text, "start = Tolower( GetDvar( \"start\" ) );")) {  // the starting points the makers left in a mission: "flame" in pel2
    char now[39];
    snprintf(now, sizeof now, "start = \"%.20s\";", where);
    logf("start at \"%s\": %s", where, script_swap(text, "start = Tolower( GetDvar(", "\"start\" ) );", 60, now) ? "ok" : "not as expected");
  }
  if (getenv("WAWSS_BANZAI") && strstr(text, "\nbanzai_wave_think()") && strstr(text, "start_by_planters()\r\n{"))  // every enemy runs at the players with the bayonet
    logf("banzai for the test: %s", script_swap(strstr(text, "start_by_planters()\r\n{"), "level.player_move_speed = 180;", ";", 60, "level thread bz();") &&
         script_swap(strstr(text, "\nbanzai_wave_think()"), "banzai_wave_think()", "chargers = 0;\r\n\t\t}\r\n\t}\r\n}", 900,
         "bz(){wait 3;getent(\"split_squad_at_planter\",\"script_noteworthy\") notify(\"trigger\");wait 2;getent(\"front_planter_guys\",\"script_noteworthy\") notify(\"trigger\");while(1){wait 1;a=getaiarray(\"axis\");for(i=0;i<a.size;i++)if(!isdefined(a[i].bz)){a[i].bz=1;a[i].banzai_no_wait=1;a[i] thread maps\\_banzai::banzai_force();}}}") ? "ok" : "not as expected");
  if (char* const a = strstr(text, "event_roof_flagplant_start()\r\n{"))  // the title waits for the beginning that is left out
    logf("the flag at once: %s", script_swap(a, "SetDvar( \"introscreen\", \"0\" );", "// disable the introscreen", 80, "flag_set(\"ber3b_introscreen_finish\");") ? "ok" : "not as expected");
  if (getenv("WAWSS_POWERS") && strstr(text, "insta_kill_on_hud( drop_item )") && strstr(text, "watch_for_drop()"))  // Insta-Kill and Double Points by themselves, for a look at their lines
    logf("power-ups for the test: %s", script_swap(text, "score_to_drop = (", "wait( 0.5 );", 1200,
         "flag_wait(\"all_players_connected\"); wait 22; level thread insta_kill_powerup(level.zombie_powerups[\"insta_kill\"]); wait 2; "
         "level thread double_points_powerup(level.zombie_powerups[\"double_points\"]); while(1){ wait 0.5;") ? "ok" : "not as expected");
#endif
#ifdef WAWSS_TEST
  if (getenv("WAWSS_QUEST")) {  // the quest of Leviathan with short waits, and its voice replaced by lines for the log
    if (strstr(text, "ee_step_3_tank_fill_up()")) {
      bool ok = true;
      for (int i = 1; i < 8; i++) {
        char from[60], to[60];
        snprintf(from, sizeof from, "play_sound_2d(\"vox_uwb_ee_step_%d\");", i), snprintf(to, sizeof to, "iprintln(\"QUEST %d\");", i);
        ok = (script_swap(text, from, from, 200, to) || i == 4) && ok;  // 4 has no voice
      }
      ok = script_swap(text, "level.tank_filled ++;", "level.tank_filled ++;", 40, "level.tank_filled+=9;") && ok;
      ok = script_swap(text, "souls_collected > 20)", "souls_collected > 20)", 60, "souls_collected > 1)") && ok;
      ok = script_swap(text, "level.collcetors_filled >= collectors.size", "level.collcetors_filled >= collectors.size", 60, "level.collcetors_filled >= 1") && ok;
      ok = script_swap(text, "//iprintln(\"step 4 begin\");", "//iprintln(\"step 4 begin\");", 60, "iprintln(\"QUEST 4\");") && ok;
      ok = script_swap(text, "level.ee_step_8_trigs_hacked = 0;", "level.ee_step_8_trigs_hacked = 0;", 80, "level.ee_step_8_trigs_hacked=0;") && ok;
      logf("the quest for the test: %s", ok ? "ok" : "not as expected");
    }
    if (strstr(text, "watch_ee_step_8_hack()"))
      logf("the last panels cheaper: %s", script_swap(text, "who.score >= 5000", "who.score >= 5000", 40, "who.score >= 5") && script_swap(text, "who.score >= 10000", "who.score >= 10000", 40, "who.score >= 5") &&
           script_swap(text, "minus_to_player_score( 10000 )", "minus_to_player_score( 10000 )", 60, "minus_to_player_score( 10 )") ? "ok" : "not as expected");
    if (strstr(text, "level.modelspawnersStep5[i].origin) < 175"))  // two of the panels are hit through windows, from afar
      logf("the panels from afar: %s", script_swap(text, "level.modelspawnersStep5[i].origin) < 175", "175", 80, "level.modelspawnersStep5[i].origin) < 600") ? "ok" : "not as expected");
    if (strstr(text, "get_valid_digger()"))
      logf("the first digger at once: %s", script_swap(text, "= 6;", "= 6;", 10, "= 1;") && script_swap(text, "= 3;", "= 3;", 10, "= 0;") && script_swap(text, "= 240;", "= 240;", 10, "= 30;") &&
           script_swap(text, "valid_diggers = array_randomize(valid_diggers);", "valid_diggers = array_randomize(valid_diggers);", 80, "") ? "ok" : "not as expected");
  }
#endif
  if (extern int g_screenOf; match_for_two() && strstr(text, "roof_coop_linkto_flagbearer()")) {  // the end of the campaign: the whole screen for the one with the flag, as on the console (give_screen)
    g_screenOf = -1;  // begun anew
    logf("the last scene on the whole screen: %s", script_swap(text, "// SRS 9/3/2008: splitscreen players", "share_screen( level.lastFlagBearer, true, true );", 200,
         "SplitViewAllowed( level.lastFlagBearer GetEntityNumber(), 0, 900 );") ? "ok" : "not as expected");
  }
  // Black Cats is a mission for one: its script knows only level.player, who is sent from gun to gun of the flying boat. In a match for two, player 2 sits at the gun opposite, and climbs
  // through the boat whenever player 1 does, with the same movements. Takes the room of a list for the makers of the game that nothing calls.
  if (match_for_two() && strstr(text, "force_players_into_seat(\"starting\")") && strstr(text, "\nscriptmodel_dump()")) {
    if (!g_roomy) g_roomy = static_cast<char*>(VirtualAlloc(nullptr, kRoomy, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (g_roomy && strlen(text) < kRoomy / 4 * 3) text = strcpy(g_roomy, text);
    const bool a = script_swap(text, "init_callbacks();", "#/", 200, "init_callbacks(); level thread two();");
    const bool b = script_swap(strstr(text, "\nscriptmodel_dump()"), "scriptmodel_dump()", "//*** SPECIAL SETUP FOR SHOWING PRESS / RETAILERS ***//", 2000,
        "two(){q=spawnstruct();q.current_seat=\"\";level.two_q=q;while(get_players().size<2)wait .05;p=get_players()[1];p endon(\"death\");p thread two_l();level thread two_go();q=level.player;while(p.sessionstate!=\"playing\"||q.in_transition)wait .05;wait 1;"
        "p two_g();p Unlink();p.in_transition=false;v=level.plane_a;s=two_o(q.current_seat);"
        
        "while(1){if(isdefined(p.current_seat)){while(s==p.current_seat||isdefined(p.two_f)){wait .05;level.two_q=p;if(q.current_seat==\"pby_frontgun\")level.two_q=q;s=two_o(two_a(q));}p two_w(s);e=two_o(two_a(q));if(e!=s){s=e;continue;}while(p.save_anim)wait .05;p.wanted_seat=s;p.in_transition=true;"
#ifdef WAWSS_TEST
        "two_say(\"MOVE \"+s);"
#endif
        "p two_mv(s,v);}"
        "n=1;d=level.default_pitch_down;if(s==\"pby_leftgun\")n=2;if(s==\"pby_rightgun\")n=3;if(s==\"pby_backgun\"){n=4;d=level.ventral_turret_pitch;}"
        "two_hold(p,q,s,v);v usevehicle(p,n);p setclientdvar(\"player_view_pitch_down\",d);p DisableTurretDismount();p.current_seat=s;p.in_transition=false;"
#ifdef WAWSS_TEST
        "two_say(\"TWO \"+s);"
#endif
        "}}");
    // At the end of a climb the camera jumps behind the gun: the mission lets it glide only for level.player, and only while the stick is pushed.
    const bool c = script_swap(text, "movement = level.player", "//plane maps\\_anim::anim_single_solo( player_hands, anim_str );", 500, "wait(0.25);self StartCameraTween(0.4);");
    const bool d = script_swap(text, "movement = level.player", "//plane maps\\_anim::anim_single_solo( player_hands, \"bank_to_right\");", 500, "wait(0.25);self StartCameraTween(0.4);");
    const bool e = script_swap(text, "/*\r\npby_custom_introscreen(", "*/", 1500,
        // The gun for player 2, given that of player 1. In the air one that covers much of the same side, so that both have the same to shoot at: the front gun turns 90 degrees to both sides, those
        // at the sides reach from 50 degrees off the nose to the tail. From the distress call until the boat has left the water (63): the other window, there are people to pull in on both sides.
        "two_o(a){z=level.plane_a.origin[2];if(isdefined(level.player.pacing_moment))level.two_s=1;if(z<250){level.two_s=2;level.two_b=undefined;}f=isdefined(level.two_s);if(f&&level.two_s==2&&z>400&&!flag(\"pby_out_of_ammo\")){level.two_s=undefined;f=false;}"
        "if(!f&&level.start_point!=\"rescue\"){if(a!=\"pby_frontgun\"&&a!=\"pby_backgun\")level.two_d=a;if(isdefined(level.two_b))return two_xs(a);return \"pby_leftgun\";}if(a==\"pby_frontgun\"||a==\"pby_backgun\"){if(f&&level.two_s==2)return get_players()[1].current_seat;return level.two_d;}"
        "level.two_d=a;if(!f)return \"pby_frontgun\";if(a==\"pby_leftgun\")return \"pby_rightgun\";return \"pby_leftgun\";}\n"
        // what fires the cannon, told only to the one at the front gun
        "two_m(t){a=get_players();for(i=0;i<2;i++)a[i] thread two_n(t);}\n"
        "two_n(t){while(self.current_seat!=\"pby_frontgun\"||self.in_transition)wait .1;wait 1;h=two_t(\"center\",320,300);"
        "h SetText(t);wait 5;h destroy();}\n"
        "two_t(a,x,y){h=newclienthudelem(self);h.x=x;h.y=y;h.alignX=a;h.alignY=\"bottom\";h.fontScale=1.5;h.sort=20;return h;}\n"
        // the start tells where, when and who: player 1 is Locke, player 2 the other gunner Booth calls, Laughlin
        // Whoever changes guns is not hurt on the way, nor in the first six seconds at the new one: with the glass gone the boats took all the health in less than two.
        // Later on a hit takes 20 at most, whatever it is (one alone could take more than all), the next one counts after 1.5 seconds, and none does while no enemy is near and in sight: boats hit through wrecks.
        "two_seen(){a=getentarray(\"script_vehicle\",\"classname\");for(i=0;i<a.size;i++){g=a[i];if(isdefined(g.vehicletype)&&(g.vehicletype==\"jap_ptboat\"||g.vehicletype==\"zero\")&&g.health>0&&distance(g.origin,level.plane_a.origin)<4500&&self two_line(g))return true;}return false;}\n"
        // A boat that is seen must not let another one hit through a wreck: the one that fired has to be in sight itself.
        "two_line(g){e=self geteye();o=g.origin+(0,0,60);return sighttracepassed(e,o,false,level.plane_a)&&bullettracepassed(e,o,false,level.plane_a);}\n"
        "two_dmg(i,a,d,f,m,w,p,v,h,x,o){if(d!=1000){t=gettime();if(isdefined(a)&&isdefined(a.vehicletype)&&a.vehicletype==\"jap_ptboat\"&&!self two_line(a)){"
#ifdef WAWSS_TEST
        "two_say(\"BEHIND \"+int(distance(self.origin,a.origin)));"
#endif
        "return;}"
        "if((isdefined(self.two_n)&&self.two_n)||(isdefined(self.two_h)&&t<self.two_h))return;if(d>20)d=20;self.two_h=t+1500;}self maps\\_callbackglobal::Callback_PlayerDamage(i,a,d,f,m,w,p,v,h,x,o);}\n"
        "two_new(){self endon(\"death\");s=\"\";e=0;x=false;h=self.health;l=0;c=0;r=true;while(1){wait .05;if(!isdefined(self.current_seat))continue;t=gettime();if(self.current_seat!=s||(isdefined(self.in_transition)&&self.in_transition)){s=self.current_seat;e=t+6000;}if(t>c){c=t+500;r=self two_seen();}"
        "if(self.health>0&&self.health<h){if(t<l||!r)self.health=h;else{if(h-self.health>20)self.health=h-20;l=t+1500;}}self.two_n=(t<e||!r);if(t<e&&self.health>0&&self.health<self.maxhealth)self.health=self.maxhealth;h=self.health;"
        "if(t<e||t<l||!r){x=true;self enableinvulnerability();}else if(x){x=false;if(flag(\"ok_to_shoot_at_player\"))self disableinvulnerability();}}}\n"
#ifdef WAWSS_TEST
        // notes for the log only: what is told to player 2 alone is not on the screen
        "two_say(t){p=get_players();if(p.size>1)p[1] iprintln(t);}\n"
#endif
        // While player 1 goes from the right window to the front, player 2 goes from the left one to the rear, opens the hatch there and stays: the two never meet on the way.
        // The scenes that come with the rear gun are player 2's then: the hatch (from where the way passes the side windows) and hanging out of it when the flak hits, up to being back in.
        "two_st(){level waittill(\"move to front for intro\");level.two_b=true;level thread anim_single_solo(level.plane_a.pilot,\"booth_coming_over_them_get_rear\");}\n"
        "two_mv(s,v){if(s==\"pby_frontgun\")self play_transition_to_front(v);else if(s==\"pby_leftgun\"){if(isdefined(level.two_s)&&!isdefined(level.two_cl)){level.two_cl=true;v thread pby_veh_idle(\"fly_up_open\",.05,\"up\",\"open\");t=12.1;if(self.current_seat==\"pby_backgun\")t=13.4;self two_hands(\"close_hatch\",t,17);}else self play_transition_to_left(v);}else if(s==\"pby_rightgun\")self play_transition_to_right(v);else if(level.start_point==\"default\"&&!isdefined(level.two_ho)){level.two_ho=true;v thread pby_veh_idle(\"fly\",.05,\"up\");self two_hands(\"open_hatch\",4.6,99);}else self play_transition_to_rear(v);}\n"
        "two_hm(a){v=level.plane_a;x=level.scr_anim[\"player_hands\"][a];o=v gettagorigin(\"origin_animate_jnt\");g=v gettagangles(\"origin_animate_jnt\");h=spawn_anim_model(\"player_hands\");h two_own(self);h.plane=v;h.direction=\"rear\";h.origin=getstartorigin(o,g,x);h.angles=getstartangles(o,g,x);h linkto(v,\"origin_animate_jnt\");v thread maps\\_anim::anim_single_solo(h,a);return h;}\n"
        "two_hands(a,t,e){v=level.plane_a;x=level.scr_anim[\"player_hands\"][a];l=getanimlength(x);h=undefined;b=0;if(isdefined(level.two_ph)&&isdefined(level.two_ph[a])){h=level.two_ph[a];level.two_ph[a]=undefined;while(!isdefined(h.two_ok))wait .05;b=h.two_ok;}else h=self two_hm(a);if(t>b)h two_ff(x,b,t,l);if(t>0){h setflaggedanimknob(\"single anim\",x,1,0,1);wait .05;}"
#ifdef WAWSS_TEST
        "s=\"HANDS \"+a+\" \"+l;n=getnotetracktimes(x,\"hatch\");for(i=0;i<n.size;i++)s+=\" hatch \"+n[i]*l;two_say(s);"
#endif
        "if(!isdefined(self.two_f))v useby(self);self.origin=h gettagorigin(\"tag_player\");self startcameratween(.4);self playerlinktoabsolute(h,\"tag_player\");if(e>l)e=l;wait e-t;self startcameratween(.4);h hide();h thread two_gone(l-e+1);}\n"
        "two_gone(t){wait t;self delete();}\n"
        "two_vis(){a=get_players();for(i=0;i<a.size;i++){d=self.origin-a[i].origin;if(length(d)<16000&&vectordot(vectornormalize(d),anglestoforward(a[i] two_look()))>.3)return true;}return false;}\n"
        "two_far2(){a=get_players();s=\"\";for(i=0;i<a.size;i++){d=self.origin-a[i].origin;s+=\" p\"+i+\" \"+int(length(d))+\" \"+int(100*vectordot(vectornormalize(d),anglestoforward(a[i] two_look())));}return s;}\n"
        "two_stay(){u=0;for(i=0;i<40&&u<6;i++){wait .5;u++;if(self two_vis())u=0;}if(u>=6)self.delete_on_death=true;"
#ifdef WAWSS_TEST
        "two_say(\"BOAT END \"+i+\" \"+u+self two_far2());"
#endif
        "}\n"
        "two_trash(){if(isdefined(self.crashing)||self.health<=0){for(i=0;i<40&&isdefined(self)&&self two_vis();i++)wait .5;if(isdefined(self))self delete();return;}self endon(\"death\");self two_stay();self notify(\"death\");}\n"
        // To begin in the middle of a movement: the picture knows nothing of a new time, only of speed, and showed the way from the front of the plane. So it runs there fast. Not hidden: a hidden one is
        // not told to the picture at all and begins anew when shown. Nobody sees it: the other player never does (two_own), and the one who goes still looks out at the gun.
        // The picture follows 4 times the speed at most: made ready long before, and stopped there.
        "two_pre(p,a,s,t){while(!isdefined(p.current_seat)||!isdefined(p.in_transition))wait .2;while(two_a(p)!=s||(isdefined(p.in_transition)&&p.in_transition)||(a==\"close_hatch\"&&!isdefined(level.two_ho)))wait .2;wait 2;if(two_a(p)!=s||p.in_transition||(a==\"open_hatch\"&&isdefined(level.two_ho)))return;h=p two_hm(a);level.two_ph[a]=h;x=level.scr_anim[\"player_hands\"][a];h two_ff(x,0,t,getanimlength(x));h.two_ok=t;}\n"
        "two_ff(x,b,t,l){"
        "wait .1;n=int((t-b)/.15+.99);r=(t-b)/(n*.05);self setflaggedanimknob(\"single anim\",x,1,0,r);wait n*.05;self setflaggedanimknob(\"single anim\",x,1,0,0);self setanimtime(x,t/l);}\n"
        // the arms one sees of oneself on the way: the other player sees the body instead
        "two_own(p){a=get_players();for(i=0;i<a.size;i++)if(a[i]!=p)self setinvisibletoplayer(a[i]);}\n"
        // On the way there: across from player 1. At the rear gun while player 1 is at the front, or when player 1 comes to the window player 2 is at.
        "two_xs(a){if(!isdefined(level.two_pa)||level.two_pa!=a){level.two_pa=a;c=two_a(get_players()[1]);r=\"pby_backgun\";if(a!=c){if(a==\"pby_rightgun\"||a==\"pby_backgun\")r=\"pby_leftgun\";if(a==\"pby_leftgun\")r=\"pby_rightgun\";}level.two_pr=r;}return level.two_pr;}\n"
        "two_out(){for(i=0;i<60&&(self.in_transition||self.current_seat!=\"pby_backgun\");i++)wait .05;self.two_f=true;self.wanted_seat=\"pby_rightgun\";self.in_transition=true;}\n"
        "two_in(h){self.two_bk=true;h hide();self two_hands(\"bank_to_right\",0,99);self two_hands(\"pby_right_to_left\",0,99);level.plane_a usevehicle(self,2);self setclientdvar(\"player_view_pitch_down\",level.default_pitch_down);self DisableTurretDismount();self.current_seat=\"pby_leftgun\";level.two_pa=two_a(level.player);level.two_pr=\"pby_leftgun\";self.in_transition=false;self.two_f=undefined;self.two_bk=undefined;}\n"
        "two_go(){level.callbackPlayerDamage=::two_dmg;level thread two_st();p=get_players();p[0] thread two_new();p[1] thread two_new();if(level.start_point==\"default\"){level.two_ph=[];level thread two_pre(p[1],\"open_hatch\",\"pby_leftgun\",4.6);level thread two_pre(p[1],\"close_hatch\",\"pby_rightgun\",12.1);}two_b2();}\n"
        // Player 2 is asked for the front gun at once: the way there takes longer than player 1 may stay. For the others once player 1 leaves.
        // the seat is still taken: tied to the boat until it is free, or it flies away from under player 2
        "two_hold(p,q,s,v){f=s==\"pby_frontgun\";if(q.current_seat!=s||(f&&q.in_transition))return;b=spawn(\"script_model\",p.origin);b setmodel(\"tag_origin\");b.angles=p.angles;b linkto(v);p playerlinktoabsolute(b,\"tag_origin\");while(q.current_seat==s&&!(f&&q.in_transition))wait .05;p unlink();b delete();}\n"
        "two_best(n){v=level.plane_a;o=two_a(get_players()[1]);s=[];s[0]=\"pby_frontgun\";s[1]=\"pby_leftgun\";s[2]=\"pby_backgun\";s[3]=\"pby_rightgun\";a=getentarray(\"script_vehicle\",\"classname\");w=0;b=self.current_seat;for(k=0;k<4;k++){if(s[k]==o||(k==2&&(!isdefined(level.two_b)||isdefined(level.two_s))))continue;t=0;if(s[k]==self.current_seat)t=.5;"
        "for(i=0;i<a.size;i++){g=a[i];if(!isdefined(g.vehicletype)||(g.vehicletype!=\"jap_ptboat\"&&g.vehicletype!=\"zero\")||g.health<=0)continue;d=g.origin-v.origin;e=length(d);y=angleclamp180(vectortoangles(d)[1]-v.angles[1]-k*90);if(e<8000&&y<60&&y>-60)t+=2-e/8000;}if(t>w){w=t;b=s[k];}}"
#ifdef WAWSS_TEST
        "two_say(\"BEST \"+n+\" \"+b);"
#endif
        "return b;}\n"
        "two_l(){while(!isdefined(level.introstring)||level.introstring.size<4)wait .05;e=level.introstring[3];self thread two_i(e,\"Petty Officer Laughlin\");get_players()[0] thread two_i(e,&\"PBY_FLY_INTROSCREEN_NAME\");e.x=-3000;}\n");
    // Player 1 has no hatch to open and is not told to go there; the story waits for it, so it goes on after the time that takes.
    char* const told = strstr(text, "level waittill(\"told to go ventral\");");
    char* const stations = strstr(text, "\nevent1_to_battle_stations()\r\n{");
    if (!told || !stations || !script_swap(told, "level anim_single_solo(level.plane_a.pilot, \"booth_coming_over_them_get_rear\");", "waittill(\"hatch_opening\");", 1500, "wait 9;") ||
        !script_swap(stations, "level.player.open_hatch = true;", ";", 40, "")) logf("Black Cats: the hatch stays with player 1");
    // Before the way home the hatch is closed by whoever sits at it, too; player 1 goes straight to the front.
    if (!script_swap(text, "level.player.pacing_moment = true;", ";", 60, "level.two_s=1;")) logf("Black Cats: player 1 closes the hatch");
    char* const falls = strstr(text, "\nevent2_falling_animation()");
    char* const seats = strstr(text, "\nevent2_seat_control()");
    int own = 0;  // the arms of these ways are the mission's
    for (const char* in : {"\nplay_transition_animation(", "\nevent2_falling_animation()"}) {
      char* const at = strstr(text, in);
      own += at && script_swap(at, "player_hands = spawn_anim_model( \"player_hands\" );", ";", 60, "player_hands=spawn_anim_model(\"player_hands\");player_hands two_own(self);");
    }
    // A boat at the end of its way was gone from one moment to the next, also while somebody shot at it. Now it stays there while one of the two can see it, for 20 seconds at most, and sinks then.
    char* const way_end = strstr(text, "\nptboat_delete_at_end_of_path()");
    char* const cleanup = strstr(text, "\nevent4_ptboat_rescue_2_cleanup()");
    bool stays = way_end && script_swap(way_end, "self.delete_on_death = true;", "self notify(\"death\");", 80, "self two_stay();self notify(\"death\");");
    stays = cleanup && script_swap(cleanup, "trash_boats[i] Delete();", ";", 40, "trash_boats[i] thread two_trash();") && stays;
    // What player 2 hits counts as what player 1 hits: a boat lost 50 for each of their hits, whatever the gun.
    // (Not where it fails the mission for hitting the other flying boat.)
    int hits = 0;
    char* const others = strstr(text, "//fail the player the friendly fire way");
    for (const char* from : {"if(attacker == level.player)", "if(attacker != level.player)", "if(self.attacker == level.player)"}) {
      const char* const now = strchr(from, '!') ? "if(!isplayer(attacker))" : strstr(from, "self") ? "if(isplayer(self.attacker))" : "if(isplayer(attacker))";
      for (char* at = others; at && (at = strstr(at, from)); hits++)
        if (!script_swap(at, from, ")", 40, now)) break;
    }
    if (!stays || hits != 4) logf("Black Cats: boats stay %d, hits of both %d", stays, hits);
    if (own != 2) logf("Black Cats: arms the other player sees, too: %d", 2 - own);
    if (!falls || !seats || !script_swap(falls, "plane UseBy(self);", ";", 40, "self two_out();plane UseBy(self);") || !script_swap(falls, "self waittill(\"switching_turret\");", ";", 60, "self two_in(player_hands);") ||
        !script_swap(seats, "level.player.fell = true;", ";", 40, "") || !script_swap(text, "level.player thread event2_falling_animation();", ";", 80, "get_players()[1] thread event2_falling_animation();")) logf("Black Cats: the fall stays with player 1");

    const bool w10 = script_swap(text, "time_until_forced_switch = 3;", "}", 60, "time_until_forced_switch = 6; }");
    // Nobody is sent to a gun the other one sits at: in the air player 1 goes to the free gun with the most enemies before it, near ones count more, or stays.
    // With both side guns manned nobody has to climb to the other side: both stay, and the story is told that the change is done.
    const bool w11 = script_swap(text, "//-- ADD IN PROPER UI ELEMENTS", "self.need_to_switch = true;", 900,
        "p=get_players()[1];n=turret_needed;c=self.current_seat;l=\"pby_leftgun\";r=\"pby_rightgun\";x=false;if(isdefined(p)&&isdefined(p.current_seat)&&two_a(p)==n){if(level.plane_a.origin[2]>250&&!(isdefined(level.two_b)&&(c==l||c==r)&&(n==l||n==r))){n=self two_best(n);self.required_seat=n;}x=(n==c||((c==l||c==r)&&(n==l||n==r)&&two_a(p)==n));}"
        "if(x){self.required_seat=c;self.need_to_switch=false;"
        "wait 3;self notify(\"switching_turret\");wait 2;self notify(\"done_switching_turrets\");return;}"
        "t=&\"PBY_FLY_SWITCH_REAR\";if(n==l)t=&\"PBY_FLY_SWITCH_LEFT\";if(n==r)t=&\"PBY_FLY_SWITCH_RIGHT\";if(n==\"pby_frontgun\")t=&\"PBY_FLY_SWITCH_FRONT\";self thread turret_switch_hud_elem(t,time_until_forced_switch);self.need_to_switch=true;");
    // In both rescues the boats come from one side. More of them for the other side, three at a time for player 2 and two for player 1, on ways the map still has. They count: the story waits for four sunk boats instead of two before it goes on.
    const bool z1 = script_swap(text, "//level thread event4_ptboat_first_wave();", "\n", 80, "level thread two_5();");
    const bool z2 = script_swap(strstr(text, "\nevent4_ptboat_first_wave()"), "event4_ptboat_first_wave()", "wait(13);\r\n\t}\r\n}", 1800,
        // the sailors who swim to player 2: they have to start on that side, there is no way around the boat for them
        "two_9(n,o){e=getent(\"survivor_rescue_\"+n,\"targetname\");if(isdefined(e)){e.origin=o;e.script_noteworthy=\"left\";}}\n"
        // and they last longer than a few shots of the boats, which aim at them
        "two_s1(){self animscripts\\shared::placeWeaponOn(self.weapon,\"none\");self.exception[\"stop_immediate\"]=::two_idle;self.health=3000;return self.script_noteworthy;}\n"
        "two_5(){two_9(\"1_0_i\",(23350,-31700,72));two_9(\"1_0_j\",(23200,-31300,72));two_9(\"1_0_l\",(23420,-32000,72));two_9(\"1_0_d\",(23050,-30900,72));two_9(\"1_0_f\",(23300,-32350,72));two_9(\"1_0_h\",(23100,-31900,72));two_9(\"2_a\",(22950,-28300,72));two_9(\"2_b\",(23000,-27600,72));"
        "level thread two_k3b();level thread two_hunt();level thread two_calm();level thread two_land();level thread two_shows();level thread two_rings();level thread two_6(\"switch_for_pby_pt\",\"speeding_up\",\"event4_transboat_2\",\"ev4_ptboat_fourth_wave_1\",\"ev4_ptboat_fourth_wave_0\");level thread two_6(\"survivor_2_go\",\"speeding_up_3\",\"ptboat_hunt_rescue_1\",\"ptboat_hunt_rescue_2\");}\n"
        "two_6(a,z,p,q,r){v=level.plane_a;v waittill(a);v endon(z);wait 4;g=level.survivors_group_1;if(a==\"survivor_2_go\")g=undefined;"
        "for(n=0;n<6;n++){b=two_7(p,g);wait 4;c=two_7(q,g);d=c;if(isdefined(r)){wait 3;d=two_7(r,g);}while(isalive(b)||isalive(c)||isalive(d))wait .5;wait 2;}}\n"
        // water runs over the picture of everybody a plane hits the water near to
        "two_8(o,d){a=get_players();for(i=0;i<a.size;i++)if(distancesquared(o,a[i].origin)<d*d){a[i] setwatersheeting(1,2);level notify(\"suggest close hit\");}}\n"
        // sharks round the boat while there are people in the water, on both sides
        "two_k3b(){v=level.plane_a;v waittill(\"switch_for_pby_pt\");for(n=0;n<40;n++){wait(12+randomint(5));if(isdefined(level.two_late))wait(12);if(!isdefined(v)||v.origin[2]>130)return;d=330+randomint(350);if(n%2)d=0-d;o=v.origin;e=1200;if(n%4>1)e=-1200;level thread two_k2((o[0]+d,o[1]+e,40),(o[0]+d*.8,o[1]-e,40),14);}}\n"
        // the ways of the boats may cross that of the plane: they keep off, and one that comes close all the same blows up
        "two_off(){self endon(\"death\");k=false;while(1){wait .1;if(!isdefined(level.plane_a)||level.plane_a.origin[2]>130)continue;d=distance2d(self.origin,level.plane_a.origin);if(d<480){self.attacker=level.undef;self notify(\"death\");return;}if(d<900&&!k){k=true;self setspeed(0,30,30);}if(d>1200&&k){k=false;self resumespeed(20);}}}\n"
        "two_7(p,g){n=getvehiclenode(p,\"targetname\");if(!isdefined(n))return level.two_none;b=spawn_and_path_a_ptboat(n,true,undefined,true);b.notify_level=true;b startpath();if(isdefined(g))b thread manage_ptboat_target(g);"
#ifdef WAWSS_TEST
        "two_say(\"BOAT \"+p);"
#endif
        "return b;}");
    const bool z3 = script_swap(text, "level waittill(\"ptboat_died\"); //-- there are only 2 now", "2 now", 60, "for(i=0;i<3;i++)level waittill(\"ptboat_died\");");
    const bool z4 = script_swap(text, "level waittill(\"ptboat_died\"); //-- both ptboats died now", "died now", 80, "for(i=0;i<3;i++)level waittill(\"ptboat_died\"); //");
    char* crash = strstr(text, "\nzero_death_thread_water_hit(");
    const bool z6 = script_swap(text, "if( distancesquared( crashing_plane.origin, level.player.origin ) < 1500 * 1500 )", "level notify(\"suggest close hit\");\r\n\t\t\t}", 260, "two_8(crashing_plane.origin,1500);") &&
        crash && script_swap(crash, "if( distancesquared( crashing_plane.origin, level.player.origin ) < 500 * 500 )", "level notify(\"suggest close hit\");\r\n\t}", 260, "two_8(crashing_plane.origin,500);");
    const bool z7 = script_swap(text, "self.side = self.script_noteworthy;", "self.script_noteworthy;", 60, "self.side=self two_s1();");
    // The mission's own shark was stiff. Its swimming is there, but played as a scene it would stay at the bottom, where the way of the shark is.
    char* shark = strstr(text, "\nshark_init()");
    const bool z8 = shark && script_swap(shark, "shark_init()", "\"shark_swim_loop\");\r\n}", 1000,
        "shark_init(){}\n"
        // The mission has no pool of blood: one spray after the other, low and spread out, where he goes under, for eight seconds.
        "two_red(o,n){if(!isdefined(n))n=9;for(i=0;i<n;i++){a=i*137;d=10+i*3;playfx(level._effect[\"drone_burst\"],(o[0]+cos(a)*d,o[1]+sin(a)*d,42));wait .3;}}\n"
        // He reaches up and is pulled under at one place, while the shark goes round him; then it dives, in one movement without a stop
        "two_jaw3(g,x,y,h,z){level thread two_red((x,y,0));f=anglestoforward((0,h,0));u=x+f[0]*50;w=y+f[1]*50;b=self.b;b moveto((u,w,z),.2);for(i=0;i<9;i++){h+=20*self.turn;f=anglestoforward((0,h,0));x+=f[0]*42;y+=f[1]*42;if(!isdefined(self.dead)){self rotateyaw(20*self.turn,.32);self moveto((x,y,46),.34);}"
        "playfx(level._effect[\"drone_burst_water\"],(u,w,64));wait .3;}if(!isdefined(self.dead)){self rotatepitch(24,1.2);self moveto((x+f[0]*380,y+f[1]*380,-190),3.6,.2,0);}b moveto((u,w,z-210),3.6,.2,0);"
        "wait 3;if(isalive(g)){g hide();g unlink();g delete();}wait .7;b delete();if(isdefined(self)&&!isdefined(self.dead))self delete();}\n"
        // The sharks can be shot: the game has two models of a hurt one that it never shows. Who is being dragged off then gets free and comes back.
        // While no boat is on the side of one of the two and the plane lies in the water, a few sharks come by there, up to two at a time: something to shoot at.
        "two_drone(){self endon(\"death\");j=randomint(60)-30;s=35+randomint(25);a=level.scr_anim[\"survivor\"][\"swim_med\"][randomint(3)];t=getanimlength(a);while(isdefined(level.plane_a)){v=level.plane_a.origin-self.origin;y=vectortoangles((v[0],v[1],0))[1]+j;if(length((v[0],v[1],0))<1300)y=90;f=anglestoforward((0,y,0));"
        "self setanimknobrestart(a,1,.2,1);self rotateto((0,y,0),1);self moveto((self.origin[0]+f[0]*s*t,self.origin[1]+f[1]*s*t,8),t);wait(t);}}\n"
        "two_early(){while(level.plane_a.origin[2]>1500)wait .1;rescue_scene_init_1();}\n"
        "two_calm(){level thread two_calm1(0);two_calm1(1);}\n"
        "two_calm1(m){w=level.plane_a;level.two_sk[m]=0;x=m;while(isdefined(w)){v=w.origin;wait 1;if(!isdefined(w))return;v=w.origin-v;p=get_players()[m];if(w.origin[2]>130||length(v)>250||level.two_sk[m]>1||(isdefined(level.two_late)&&level.two_sk[m]>0)||!isdefined(p)||!isdefined(p.current_seat)||p.in_transition)continue;"
        "r=anglestoright(w.angles);if(p.current_seat==\"pby_leftgun\")r=(0-r[0],0-r[1],0);else if(p.current_seat!=\"pby_rightgun\")continue;a=getentarray(\"script_vehicle\",\"classname\");b=0;for(i=0;i<a.size;i++){g=a[i];if(!isdefined(g.vehicletype)||g.vehicletype!=\"jap_ptboat\"||isdefined(g.crashing)||g.health<=0)continue;d=g.origin-w.origin;if(length(d)<5500&&vectordot(d,r)>0)b++;}if(b>0)continue;"
        "x++;f=anglestoforward(w.angles);if(x%2)f=(0-f[0],0-f[1],0);k=1100;c=w.origin+v*6+r*(520+randomint(450));"
        "level thread two_k4((c[0]-f[0]*k,c[1]-f[1]*k,30),(c[0]+f[0]*k,c[1]+f[1]*k,30),m);wait(4+randomint(5));if(isdefined(level.two_late))wait(7);}}\n"
        "two_k4(o,e,m){level.two_sk[m]++;"
#ifdef WAWSS_TEST
        "two_say(\"CALM \"+m+\" \"+level.two_sk[m]);"
#endif
        "two_k2(o,e,13);level.two_sk[m]--;}\n"
        // At a gun the game gives the angles of the view as seen from the seat, not from the world.
        "two_look(){g=self getplayerangles();y=level.plane_a.angles[1]+g[1];if(self.current_seat==\"pby_leftgun\")y+=90;if(self.current_seat==\"pby_rightgun\")y-=90;return(g[0],y,0);}\n"
        // The model of the shark has nothing a bullet could hit: whoever fires with it in their sight hits it.
        "two_hit(){self endon(\"death\");n=0;w=0;v=170;while(n<300){u=self.origin;wait .1;v=(v+distance2d(u,self.origin)*10)*.5;h=0;if(self.origin[2]>0){a=get_players();for(i=0;i<a.size;i++){p=a[i];if(!p attackbuttonpressed()||!isdefined(p.current_seat)||(isdefined(p.in_transition)&&p.in_transition))continue;"
        "e=p geteye();f=anglestoforward(p two_look());o=self.origin+(0,0,15);d=vectordot(o-e,f);if(d<100||d>3000)continue;c=distance(e+f*d,o);"
#ifdef WAWSS_TEST
        "if(c<400&&gettime()>w){w=gettime()+500;two_say(\"AIM p\"+i+\" off \"+int(c)+\" far \"+int(d)+\" hit \"+n);}"
#endif
        "if(c<85+d*.04)h+=50;}}"
#ifdef WAWSS_TEST
        "if(getdvar(\"two_kill\")==\"1\"&&distance2d(self.origin,level.plane_a.origin)<1000&&randomint(4)==0)h=50;"
#endif
        "if(h==0)continue;n+=h;playfx(level._effect[\"drone_burst_water\"],(self.origin[0],self.origin[1],60));if(n>150)self setmodel(\"greatwhite_shark2_dmg2\");else if(n>50)self setmodel(\"greatwhite_shark2_dmg1\");}"

        "self.dead=true;"
#ifdef WAWSS_TEST
        "two_say(\"SHARK DEAD\");"
#endif
        "level thread two_red(self.origin,5);f=anglestoforward((0,self.angles[1],0));o=self.origin;"
        // it glides on with the speed it had, less and less, turns belly up while it slowly gets lower, goes up and down on the swell, lower every time, and is gone
        "if(v<130)v=130;if(v>480)v=480;x=randomint(4);"
#ifdef WAWSS_TEST
        "two_say(\"DIE \"+x);"
#endif
        "if(x>0){self two_die(x,o,f,v);return;}v=v*1.7;self moveto((o[0]+f[0]*v,o[1]+f[1]*v,38),3.4,0,3.4);wait .3;self rotateroll(172,3.4,.7,1.6);wait 3.1;o=o+f*v;self moveto((o[0]+f[0]*14,o[1]+f[1]*14,33),2.4,1,1);wait 2.4;"
        "for(i=0;i<6;i++){k=1-2*(i%2);self moveto((o[0]+f[0]*(18+i*5),o[1]+f[1]*(18+i*5),33-i*2+k*5),1.7,.8,.8);self rotateroll(k*8,1.7,.8,.8);wait 1.7;}"
        "self rotatepitch(20,7,3,1);self moveto((o[0]+f[0]*110,o[1]+f[1]*110,-190),12,8,0);wait 11.8;self delete();}\n"

        "two_free(){self notify(\"two_end\");self unlink();self setcandamage(true);self stopanimscripted();self.fell=undefined;self.hanging_on=undefined;self.sw_t=undefined;if(!isdefined(self.rescue_tag)){self thread two_far();return;}self.rescue_tag=undefined;self.activity=\"swimming\";"
        "self thread rescue_scenario();self thread survivor_update_pos();self thread survivor_watch_for_goal();if(self.side==\"left\")self thread two_swim();}\n"
        // One man: waves, looks around, is grabbed and goes under. The blood comes while he is still to be seen, never afterwards.
        "two_lost2(g,o,y,c,e){m=spawn(\"script_model\",(o[0],o[1],-110));m.angles=(0,y,0);if(isdefined(e)){m.origin=(e[0],e[1],-110);m.angles=(0,vectortoangles(o-e)[1],0);}m setmodel(g.model);n=g getattachsize();for(i=0;i<n;i++)m attach(g getattachmodelname(i),g getattachtagname(i));m useanimtree(#animtree);s=level.scr_anim[\"survivor\"];"
        "m setanimknobrestart(s[\"wave_0\"],1,0,1);m.hx=m.origin[0];m.hy=m.origin[1];m.hz=0;m thread two_level();m thread two_sink(72,1.2);if(isdefined(e)){x=s[\"swim_far\"][1];t=int(getanimlength(x)*20);w=level.plane_a;z=w.origin;u=(0,0,0);for(i=0;i<160;i++){if(i%t==0)m setanimknobrestart(x,1,.2,1);u=u*.94+(w.origin-z)*.06;v=u*(160-i);z=w.origin;if(length(v)>400)v=vectornormalize(v)*400;f=anglestoforward((0,w.angles[1]+y,0));o=(z[0]+v[0]+f[0]*950,z[1]+v[1]+f[1]*950,o[2]);d=(o[0]-m.hx,o[1]-m.hy,0)*(1/(160-i));if(length(d)>9)d=vectornormalize(d)*9;m.hx+=d[0];m.hy+=d[1];wait .05;}o=(m.hx,m.hy,o[2]);m setanimknobrestart(s[\"wave_0\"],1,.4,1);m rotateyaw(randomint(60)-30,.8);wait 1.5;m thread two_lost3(o);}else if(c)m thread two_lost4(o);n=0;while(1){n++;t=s[\"wave_0\"];m setanimknobrestart(t,1,.3,1);t=getanimlength(t);for(i=0;i<t*20&&!isdefined(m.look);i++)wait .05;if(isdefined(m.look)||(!c&&n>1))break;if(n>40){m delete();return;}}"
        // something touched it: it stops waving and looks around. Then it is grabbed, the arms go up while it sinks, held for a moment, and is gone. The blood comes after that.
        "m setanimknobrestart(s[\"float_\"+randomint(4)],1,.35,1);d=1-2*randomint(2);wait .3;m rotateyaw(d*60,.6,.2,.3);wait .9;m rotateyaw(d*-125,.8,.3,.3);wait 1.1;if(c)for(i=0;i<40&&!isdefined(m.go);i++)wait .05;if(c&&!isdefined(m.go)){m setanimknobrestart(s[\"wave_0\"],1,.3,1);wait 25;m delete();return;}"
        "f=anglestoforward((0,randomint(360),0));t=s[\"shark\"];m setanimknobrestart(t,1,.2,.7);"
#ifdef WAWSS_TEST
        "two_say(\"PULL \"+getanimlength(t)+\" far \"+int(distance2d(o,level.plane_a.origin)));"
#endif
        "playfx(level._effect[\"zero_part_splash_small\"],(o[0],o[1],64));m thread two_told();m two_sink(61,.35);m two_sink(72,.7);playfx(level._effect[\"zero_part_splash_small\"],(o[0],o[1],64));m thread two_sink(48,2.4);wait .9;level thread two_pool(o+f*10);wait 1.6;m two_sink(26,1.3);m two_sink(-80,2.5);m delete();}\n"
        // These movements push a man out of the water or pull him down at once: his head is kept at the height it should have, whatever they do.
#ifdef WAWSS_TEST
        "two_told(){self endon(\"death\");s=\"\";for(i=0;i<14;i++){s=s+\" \"+int(self gettagorigin(\"j_head\")[2]);wait .4;}two_say(\"UNDER\"+s);}\n"
#else
        "two_told(){}\n"
#endif
        "two_level(){self endon(\"death\");while(1){self moveto((self.hx,self.hy,self.hz-self gettagorigin(\"j_head\")[2]+self.origin[2]),.1);wait .05;}}\n"
        "two_sink(z,t){self endon(\"death\");a=self.hz;n=int(t*20);for(i=1;i<=n;i++){k=i/n;self.hz=a+(z-a)*k*k*(3-2*k);wait .05;}}\n"

        // Three groups along the way of the landing swim for their lives. Two men in the middle of each wave; when the plane is nearly there the sharks come for these.
#ifdef WAWSS_TEST
        "two_tell(a,k){g=two_man();m=spawn(\"script_model\",(20000,-30000+k*100,-300));m setmodel(g.model);n=g getattachsize();for(i=0;i<n;i++)m attach(g getattachmodelname(i),g getattachtagname(i));m useanimtree(#animtree);x=level.scr_anim[\"survivor\"][a];m setanimknobrestart(x,1,0,1);t=getanimlength(x);s=\"\";for(i=0;i<10;i++){wait(t/10);s=s+\" \"+int(m gettagorigin(\"j_head\")[2]+300);}two_say(\"TELL \"+a+\" \"+int(t*10)+\" :\"+s);m delete();}\n"
#endif
        // of the four ways to wave only wave_0 is as high in the water as the rest, the others stand 24 higher
        "two_man(){a=getaiarray();g=level.two_none;for(i=0;i<a.size;i++)if(isdefined(a[i].animname)&&a[i].animname==\"survivor\"&&isalive(a[i])&&(!isdefined(g)||randomint(3)==0))g=a[i];return g;}\n"
        "two_land(){while(!isdefined(two_man()))wait .2;wait .3;"
#ifdef WAWSS_TEST
        "for(i=0;i<4;i++){level thread two_tell(\"wave_\"+i,i);level thread two_tell(\"float_\"+i,i+4);}level thread two_tell(\"shark\",8);"
#endif
        "level thread two_group((20680,-38140,-15));level thread two_group((22180,-35160,-15));level thread two_group((23373,-35861,-15));}\n"
        "two_group(o){"
#ifdef WAWSS_TEST
        "two_say(\"GROUP \"+int(o[0])+\" \"+int(o[1]));level thread two_ring(o,520,9);level thread two_ring((o[0]+cos(60)*300,o[1]+sin(60)*300,0),300,12);"
#endif
        "f=anglestoforward((0,60,0));r=anglestoright((0,60,0));for(i=0;i<10;i++){g=two_man();if(!isdefined(g))return;x=(i%5)*330-760+randomint(200);y=int(i/5)*300-190+randomint(170);p=(o[0]+f[0]*x+r[0]*y,o[1]+f[1]*x+r[1]*y,-15);if(i==2||i==6)level thread two_lost2(g,p,randomint(360),true);else level thread two_crowd(g,(p[0],p[1],8));wait .1;}}\n"
        "two_leave(){self.quiet=true;level thread two_crowd(self,(self.origin[0],self.origin[1],8));self delete();}\n"
        "two_lap(){self endon(\"death\");if(isdefined(self.fell)||isdefined(self.rescue_tag)){wait .2;return;}if(!isdefined(self.lap_y)){v=self.origin-level.plane_a.origin;self.lap_y=vectortoangles((v[0],v[1],0))[1]+randomint(90)-45;self.lap_t=1-2*randomint(2);}self.lap_y+=self.lap_t*(30+randomint(25));"
        "x=level.scr_anim[\"survivor\"][\"swim_med\"][randomint(3)];self animscripted(\"two_lap\",self two_z0(),(0,self.lap_y,0),x);wait(getanimlength(x));}\n"
        "two_float(g){m=spawn(\"script_model\",g.origin);m.angles=g.angles;m setmodel(g.model);n=g getattachsize();for(i=0;i<n;i++)m attach(g getattachmodelname(i),g getattachtagname(i));g hide();m useanimtree(#animtree);m setanimknobrestart(level.scr_anim[\"survivor\"][\"dead\"],1,0,1);m.hx=m.origin[0];m.hy=m.origin[1];m.hz=62;m thread two_level();wait 7;m two_sink(-60,8);m delete();}\n"
        "two_crowd(g,o){m=spawn(\"script_model\",o);m.angles=(0,50+randomint(20),0);m setmodel(g.model);n=g getattachsize();for(i=0;i<n;i++)m attach(g getattachmodelname(i),g getattachtagname(i));m useanimtree(#animtree);a=level.scr_anim[\"survivor\"][\"swim_far\"][1];t=getanimlength(a)/1.2;f=anglestoforward(m.angles);m setanimknobrestart(a,1,0,1.2);wait(.05+randomfloat(t));"
        "for(i=0;i<60;i++){w=level.plane_a;if(!isdefined(w))break;m setanimknobrestart(a,1,.1,1.2);if(distance2d(w.origin,m.origin)<3500)m moveto(m.origin+f*60*t,t);wait(t);}m delete();}\n"
        // Twice in every rescue (three times for player 1, whose window has fewer) somebody swims into the view of each player, waves and is taken there: nobody misses it. Beside the gun and not
        // too near: right below the window half a screen shows him at its lower edge, behind the gun. The boat drifts on meanwhile: he swims to where the window will be.
        "two_shows(){w=level.plane_a;w waittill(\"switch_for_pby_pt\");n=0;while(isdefined(w)){v=w.origin;wait 1;if(!isdefined(w)||w.origin[2]>130)return;if(distance2d(v,w.origin)>90){n=0;continue;}n++;if(n==5||n==26)level thread two_show(1);if(n==9||n==19||n==33)level thread two_show(0);}}\n"
        "two_show(i){for(k=0;k<12;k++){p=get_players()[i];g=two_man();if(!isdefined(p)||!isdefined(g))return;if(isdefined(p.current_seat)&&!p.in_transition){w=level.plane_a.origin;y=level.plane_a.angles[1];if(p.current_seat==\"pby_leftgun\")y+=90;if(p.current_seat==\"pby_rightgun\")y-=90;d=angleclamp180(p two_look()[1]-y);if(d>45)d=45;if(d<-45)d=-45;s=1-2*randomint(2);if(d>12)s=-1;if(d<-12)s=1;y+=d+s*(19+randomint(7));f=anglestoforward((0,y,0));o=(w[0]+f[0]*950,w[1]+f[1]*950,-15);j=75;if(randomint(2))j=-75;f=anglestoforward((0,y+j,0));e=(w[0]+f[0]*1050,w[1]+f[1]*1050,-15);"
        "if(bullettrace((o[0],o[1],700),(o[0],o[1],75),false,level.undef)[\"fraction\"]==1){"
#ifdef WAWSS_TEST
        "two_say(\"SHOW \"+i);"
#endif
        "level thread two_lost2(g,o,y-level.plane_a.angles[1],true,e);return;}}wait 1;}}\n"
        // Where people swim there are sharks: they go round them. Most of them at the first rescue, few later on.
        "two_rings(){w=level.plane_a;level thread two_late();w waittill(\"switch_for_pby_pt\");wait 3;for(n=0;n<30;n++){if(!isdefined(w)||w.origin[2]>130)return;a=getaiarray();g=level.two_none;c=0;for(i=0;i<a.size;i++){if(!isdefined(a[i].animname)||a[i].animname!=\"survivor\"||isdefined(a[i].fell)||isdefined(a[i].rescue_tag))continue;d=distance2d(a[i].origin,w.origin);if(d<750||d>2000)continue;c++;if(randomint(c)==0)g=a[i];}"
        "if(isalive(g)){"
#ifdef WAWSS_TEST
        "two_say(\"RING \"+int(distance2d(g.origin,w.origin)));"
#endif
        "level thread two_ring(g.origin,170+randomint(120),8);}wait(8+randomint(5));if(isdefined(level.two_late))wait 14;}}\n"
        "two_late(){level.plane_a waittill(\"speeding_up\");level.two_late=true;}\n"
        "two_ring(o,r,n){d=1-2*randomint(2);a=randomint(360);p=(o[0]+cos(a)*r,o[1]+sin(a)*r,0);m=spawn(\"script_model\",(p[0],p[1],-60));m setmodel(\"greatwhite_shark2\");m.angles=(0,a+90*d,0);m two_fin();for(i=0;i<n&&isdefined(m)&&!isdefined(m.dead);i++){b=a+30*d;q=(o[0]+cos(b)*r*1.155,o[1]+sin(b)*r*1.155,0);a+=60*d;e=(o[0]+cos(a)*r,o[1]+sin(a)*r,0);m two_way(p,q,e,r*1.05/140);p=e;}if(isdefined(m)&&!isdefined(m.dead)){f=anglestoforward(m.angles);m moveto(m.origin+(f[0]*300,f[1]*300,-120),2.5,0,0);wait 2.5;if(isdefined(m)&&!isdefined(m.dead))m delete();}}\n"
        // Boats at player 2's window on the first way over the ships, where the mission has them all in front of player 1.
        "two_b2(){v=level.plane_a;if(level.start_point!=\"default\")return;while(v.origin[2]>4800)wait .2;a=strtok(\"0 1 5 7 0 1 2 4\",\" \");for(i=0;i<a.size;i++){two_7(\"second_pass_pt_boat_\"+a[i]);wait 1.2;}two_b3();}\n"
        // On the way there, until the hatch is closed: always boats at the window player 2 is at. They begin ahead of the boat, where neither window looks, on the ways the mission has for its own.
        "two_b3(){v=level.plane_a;m=[];r=strtok(\"first_pass_pt_boat_0 first_pass_pt_boat_2 first_pass_pt_boat_extra_0 first_pass_pt_boat_extra_1 first_pass_pt_boat_extra_2 second_pass_pt_boat_0 second_pass_pt_boat_1 second_pass_pt_boat_2 second_pass_pt_boat_4 second_pass_pt_boat_5 second_pass_pt_boat_6 second_pass_pt_boat_7 third_pass_pt_boat_0 third_pass_pt_boat_1 fourth_pass_pt_boat_0 fourth_pass_pt_boat_1\",\" \");"
        "for(i=0;i<r.size;i++){n=getvehiclenode(r[i],\"targetname\");for(k=0;k<14&&isdefined(n)&&isdefined(n.target);k++){n.two_u=0;m[m.size]=n;n=getvehiclenode(n.target,\"targetname\");}wait .05;}"
        "level.two_sa=[];level thread two_sh();h=0;while(!isdefined(level.two_s)){h=1-h;wait .5;s=two_a(get_players()[h]);k=0;if(s==\"pby_leftgun\")k=1;if(s==\"pby_rightgun\")k=-1;if(v.origin[2]>3500)continue;if(s==\"pby_backgun\"){two_bh(v);continue;}if(k==0)continue;c=0;a=getentarray(\"script_vehicle\",\"classname\");"
        "for(i=0;i<a.size;i++)if(isdefined(a[i].vehicletype)&&a[i].vehicletype==\"jap_ptboat\"&&a[i].health>0&&!isdefined(a[i].im_a_shark)){y=two_yw(v,a[i].origin)*k;if(y>5&&y<125&&distance2d(a[i].origin,v.origin)<7500)c++;}if(c>h*2)continue;"
        "b=undefined;w=9999;for(i=0;i<m.size;i++){n=m[i];if(n.two_u>gettime())continue;y=two_yw(v,n.origin)*k;e=distance2d(n.origin,v.origin);if(y<7||y>30||e<2800||e>7500)continue;e=abs(e-4500);if(e<w){w=e;b=n;}}if(isdefined(b)){b.two_u=gettime()+15000;q=two_7(b.targetname);if(isdefined(q))q thread two_se();}else two_sl(v,k);}}\n"
        // Behind: they come from beside the plane, where nobody looks, and turn in after it.
        "two_bh(v){if(isdefined(level.two_bt)&&level.two_bt>gettime())return;c=0;a=getentarray(\"script_vehicle\",\"classname\");for(i=0;i<a.size;i++)if(isdefined(a[i].vehicletype)&&a[i].vehicletype==\"jap_ptboat\"&&a[i].health>0&&!isdefined(a[i].im_a_shark)&&abs(two_yw(v,a[i].origin))>80&&distance2d(a[i].origin,v.origin)<5500)c++;if(c>2)return;level.two_bt=gettime()+900;level.two_bk=!isdefined(level.two_bk)||!level.two_bk;n=level.two_sa.size;two_sl(v,1-2*level.two_bk,true);if(level.two_sa.size>n)level.two_bt=gettime()+3500;}\n"
        // no ship in the way
        "two_clear(o,g){f=anglestoforward((0,g,0));s=anglestoright((0,g,0));for(i=-1;i<2;i++)for(h=60;h<200;h+=120){a=o+(s[0]*i*160,s[1]*i*160,h);if(!bullettracepassed(a,a+(f[0]*2600,f[1]*2600,0),false,undefined))return false;}return true;}\n"
        // No way of the mission there (while the boat turns back to the ships): one that goes straight on. sail() in wawss.cpp moves it, the script tells where it began, where it heads and when.
        "two_sl(v,k,z){e=4500;y=22;if(abs(angleclamp180(v.angles[2]))>6){e=6500;y=45;}if(isdefined(z)){e=1100+randomint(700);y=95;}f=anglestoforward((0,v.angles[1]+k*y,0));x=int(v.origin[0]+f[0]*e);y=int(v.origin[1]+f[1]*e);n=0;for(i=0;i<level.two_sa.size;i++)if(isdefined(level.two_sa[i])&&level.two_sa[i].health>0){n++;if(distance2d(level.two_sa[i].origin,(x,y,0))<900)return;}if(isdefined(z)&&!two_clear((x,y,0),v.angles[1]-k*42))return;if(n>5||(!isdefined(z)&&y>46000&&y<53500&&x>-21000&&x<4000))return;"
        "g=int(v.angles[1]+k*(randomint(40)-10));if(isdefined(z))g=int(v.angles[1]-k*42);d=\"dest_ptboat_rescue\"+randomintrange(1,4);b=spawnvehicle(\"vehicle_jap_ship_ptboat\",\"new_boat\",\"jap_ptboat\",(x,y,64),(0,g,0),d);b thread ptboat_torpedo_watch();b.cycle_time=1.5;b.vehicletype=\"jap_ptboat\";maps\\_vehicle::vehicle_init(b);b.destructible_def=d;b thread ptboat_destructible_damage_thread();"
        "b.has_engine_sound=true;b playloopsound(\"pt_engines\");b.two_w=\" \"+b getentitynumber()+\" \"+x+\" \"+y+\" \"+g+\" \"+gettime();level.two_sa[level.two_sa.size]=b;b thread two_sk();b thread two_se();two_say(\"SAIL \"+k+b.two_w+\" roll \"+v.angles[2]);}\n"
        "two_sk(){self waittill(\"death\");if(!isdefined(self)||!isdefined(self.delete_on_death))two_say(\"SUNK\");}\n"
        "two_se(){self endon(\"death\");v=level.plane_a;for(i=0;i<30;i++){wait 2;if(distance2d(self.origin,v.origin)>3500&&!self two_vis())break;}self two_stay();self notify(\"death\");}\n"
        "two_sh(){n=1;while(n||!isdefined(level.two_s)){n=0;s=\"\"+gettime();a=[];for(i=0;i<level.two_sa.size;i++){b=level.two_sa[i];if(isdefined(b)&&b.health>0){s+=b.two_w;a[n]=b;n++;}}level.two_sa=a;setdvar(\"two_sail\",s);wait .05;}setdvar(\"two_sail\",\"0\");}\n"

        "two_yw(v,o){return angleclamp180(vectortoangles(o-v.origin)[1]-v.angles[1]);}\n"
        "two_lost4(o){self endon(\"death\");w=level.plane_a;v=w.origin;while(1){wait .25;if(!isdefined(w))return;l=distance2d(w.origin,v)*4;v=w.origin;if(distance2d(v,o)<l*2.7+400)break;}wait(randomfloat(1.4));self thread two_lost3(o);}\n"
        "two_lost3(o){f=anglestoforward((0,randomint(360),0));p=(o[0]-f[0]*760,o[1]-f[1]*760,30);e=(o[0]-f[0]*260,o[1]-f[1]*260,30);r=anglestoright(vectortoangles(f));q=(p[0]+e[0])*.5;s=spawn(\"script_model\",p);s setmodel(\"greatwhite_shark2\");s.angles=vectortoangles(e-p);s two_fin();"
        "s two_way(p,(q+r[0]*200,(p[1]+e[1])*.5+r[1]*200,0),e,1.7);if(!isdefined(s)||isdefined(s.dead))return;self.look=true;s rotatepitch(26,.7);s moveto((o[0],o[1],-170),1.2,.2,0);wait 1.8;if(!isdefined(s)||isdefined(s.dead))return;self.go=true;s delete();}\n"
        // the only blood there is here is a fountain: laid flat, outwards over the water, it is a pool that grows
        "two_pool(o){for(i=0;i<4;i++){a=i*137;d=i*9;f=(cos(a),sin(a),.04);playfx(level._effect[\"drone_burst\"],(o[0]+f[0]*d,o[1]+f[1]*d,54),f,(0,0,1));wait .25;}}\n"
        // three more ways to die: it thrashes and turns on its side; it rears up a little and falls on its back; it goes limp and slides down head first, without turning over
        "two_die(x,o,f,v){y=self.angles[1];s=\"zero_part_splash_small\";if(x==1){o=o+f*v*1.3;self moveto((o[0],o[1],41),2.6,0,2.6);for(i=0;i<6;i++){k=1-2*(i%2);self rotateto((0,y+k*(26-i*3),k*14),.3);playfx(level._effect[s],(self.origin[0],self.origin[1],64));wait .32;}self rotateto((0,y+12,104),1.8,.4,.8);wait 1.9;self two_bob(o,f,3,36);self two_down(o,f,-26);return;}"
        "if(x==2){p=o+f*v*.5;self moveto((p[0],p[1],50),.8,0,.5);self rotateto((-22,y,0),.8,.2,.3);playfx(level._effect[s],(o[0],o[1],64));wait .85;p=o+f*v;self moveto((p[0],p[1],33),1.1,.6,.2);self rotateto((0,y,90),1,.3,0);wait 1;playfx(level._effect[s],(p[0],p[1],64));self rotateto((0,y,172),1.5,0,.9);wait 1.6;self two_bob(p,f,4,34);self two_down(p,f,20);return;}"
        "o=o+f*v*1.4;self moveto((o[0],o[1],34),2.6,0,1.8);self rotateto((9,y,16),1.2,.2,.6);wait 2.3;self rotateto((42,y+14,24),4,1.4,1);self moveto((o[0]+f[0]*240,o[1]+f[1]*240,-190),8,3,0);wait 7.8;self delete();}\n"
        "two_bob(o,f,n,z){for(i=0;i<n;i++){k=1-2*(i%2);self moveto((o[0]+f[0]*(i+1)*6,o[1]+f[1]*(i+1)*6,z-i*2+k*5),1.7,.8,.8);self rotateroll(k*8,1.7,.8,.8);wait 1.7;}}\n"
        "two_down(o,f,p){self rotatepitch(p,6,2,1);self moveto((o[0]+f[0]*130,o[1]+f[1]*130,-190),11,6,0);wait 10.8;self delete();}\n"
        "two_fin(){self thread two_hit();self useanimtree(#animtree);self setanim(level.scr_anim[\"shark\"][\"idle\"][0],1,.1,1);}\n"
        "two_k2(o,e,t){m=spawn(\"script_model\",o);m setmodel(\"greatwhite_shark2\");m.angles=vectortoangles(e-o);m two_fin();c=((o[0]+e[0])*.5,(o[1]+e[1])*.5,0);s=260;if(randomint(2))s=-260;q=((o[0]+c[0])*.5+s,(o[1]+c[1])*.5,0);m two_way(o,q,c,t*.5);m two_way(c,(c[0]*2-q[0],c[1]*2-q[1],0),e,t*.5);if(isdefined(m)&&!isdefined(m.dead))m delete();}");
    char* aim = strstr(text, "\nmanage_ptboat_target(");
    const bool z9 = aim && script_swap(aim, "self endon(\"death\");", "!IsDefined(self.rescued))", 200, "self endon(\"death\");self two_aim();for(i=0;i<_targets.size;i++){if(isalive(_targets[i])&&!isdefined(self.rescued))");
    // Whom nobody pulls in is taken by a shark, which pulls him out to where the one at the gun sees it. The mission has an animation for him that it never plays, and a group of sharks whose ways the map does not have.
    char *jaw = strstr(text, "\nsharks_big_group()"), *sink = strstr(text, "//-- now we make him sink or something"), *attach = strstr(text, "\nspawn_and_attach_shark()");
    const bool z10 = jaw && script_swap(jaw, "sharks_big_group()", "new_shark StartPath();\r\n}", 900,
        "sharks_big_group(){}\nsharks_rescue_one(){}\n"
        // from one point to another in a bend, as something that swims; b: who it has in its mouth
        "two_way(p,q,e,t,b,z){c=39;if(isdefined(b))c=47;n=int(t*10);for(i=1;i<=n;i++){if(!isdefined(self)||isdefined(self.dead))return;k=i/n;if(t>5)k+=.03*sin(k*720);u=1-k;x=p[0]*u*u+q[0]*2*u*k+e[0]*k*k;y=p[1]*u*u+q[1]*2*u*k+e[1]*k*k;d=((q[0]-p[0])*u+(e[0]-q[0])*k,(q[1]-p[1])*u+(e[1]-q[1])*k,0);h=vectortoangles(d)[1];"
        "j=angleclamp180(h-self.angles[1]);l=0-j*3;if(l>28)l=28;if(l<-28)l=-28;self rotateto((0,self.angles[1]+j,l),.15);self moveto((x,y,c),.15);if(isdefined(b)){f=anglestoforward((0,h,0));b moveto((x+f[0]*50,y+f[1]*50,z),.15);if(i%3==0)playfx(level._effect[\"zero_part_splash_small\"],(b.origin[0],b.origin[1],64));}wait .1;}}\n"
        // It comes along the boat from afar, takes him in passing and swims on in the same bend to where the one at the gun looks (nearer than 450 the water is below their picture).
        "two_jaw(g,o){w=level.plane_a;v=w.origin;wait .1;v=(w.origin-v)*10;r=anglestoright(w.angles);if(g.side==\"left\")r=(0-r[0],0-r[1],0);a=anglestoforward(w.angles);t=2.4;l=isdefined(g.rescue_tag)&&g.rescue_tag!=\"\";e=o;p=level.two_none;"
        "if(l){t=getanimlength(level.scr_anim[\"survivor\"][g.fall_anim])-.1;if(t<1.5)t=1.5;p=two_s2(\"pby_\"+g.side+\"gun\");c=vectortoangles(r)[1];n=0;if(isdefined(p)&&isplayer(p))n=angleclamp180(p two_look()[1]-c);if(n>45)n=45;if(n<-45)n=-45;"
        "f=anglestoforward((0,c+n,0));o=o+v*t;s=v*(t+3);e=(w.origin[0]+f[0]*580+s[0],w.origin[1]+f[1]*580+s[1],0);if(vectordot(e-o,a)<0)a=(0-a[0],0-a[1],0);}"
        "q=(o[0]-a[0]*380,o[1]-a[1]*380,0);b=(q[0]-a[0]*450+r[0]*650,q[1]-a[1]*450+r[1]*650,30);m=two_jaw2(b,(q[0],q[1],30));m.turn=1;if(a[0]*r[1]-a[1]*r[0]<0)m.turn=-1;m two_way(b,q,o,t);"
        "while(isalive(g)&&!isdefined(g.fell))wait .05;if(!isdefined(m)||isdefined(m.dead)){if(isalive(g))g thread two_free();return;}if(!isalive(g)){m delete();return;}z=g.origin[2];if(isdefined(g.swim_z))z=g.swim_z;"
        "b=spawn(\"script_model\",(o[0],o[1],z));b setmodel(\"tag_origin\");b.angles=m.angles;m.b=b;g notify(\"stop treading\");g stopanimscripted();g linkto(b);if(l){g thread two_cry();q=(o[0]+a[0]*330,o[1]+a[1]*330,0);m two_way(o,q,e,1.7,b,z);"
        // a round out there with him, away from the boat: time to shoot it before it pulls him under
        "d=vectornormalize((e[0]-q[0],e[1]-q[1],0));n=(0-d[1],d[0],0);u=1;if(vectordot(n,r)<0){u=-1;n=(d[1],0-d[0],0);}if(isdefined(m))m.turn=u;q=e+d*150;s=q+n*150;m two_way(e,q,s,1.6,b,z);m two_way(s,s+n*150,e+n*300,1.6,b,z);"
        "if(!isdefined(m)||isdefined(m.dead)){if(isalive(g))g thread two_free();wait .1;b delete();return;}if(isalive(g)){g notify(\"two_end\");g stopanimscripted();}}if(isalive(g))g thread two_end();m two_jaw3(g,m.origin[0],m.origin[1],m.angles[1],z);}"
);
    const bool z11 = attach && script_swap(attach, "spawn_and_attach_shark()", "\r\n}", 400,
        "two_jaw2(a,b){m=spawn(\"script_model\",a);m setmodel(\"greatwhite_shark2\");m.angles=vectortoangles(b-a);m two_fin();return m;}");
    const bool z12 = z10 && z11 && sink && script_swap(sink, "//-- now we make him sink or something", "self DoDamage(self.health + 1000, self.origin);", 300,
        "self setcandamage(false);self unlink();level thread two_jaw(self,self.plane gettagorigin(self.rescue_tag));self.plane anim_single_solo(self,self.fall_anim,self.rescue_tag);self.fell=true;wait 4;");
    // In the mission one sailor at a time holds on to the boat. Here each window has a place of its own, with its own words for the one who sits there.
    const int sides = script_every(text, "\nrescue_scenario()", "\nsurvivor_run_swim()", "\"rescue_ready\"", "\"rescue_ready\"+self.side") + script_every(text, "\nrescue_scenario()", "\nsurvivor_run_swim()", "\"saver_ready\"", "\"saver_ready\"+self.side");
    script_swap(strstr(text, "\nrescue_scenario()"), "self.plane pby_veh_idle(idle_holder);", "self.plane pby_veh_idle(idle_holder);", 80, "self.plane pby_veh_idle(\"float\");");  // two at the same time: not the pose of the other rescue
    const bool hud = script_swap(strstr(text, "\nsurvivor_watch_for_goal()"), "\tturret_rescue_hud_elem();", "\tturret_rescue_hud_elem();", 60, "\tself thread two_help();") &&
        script_swap(text, "\nsurvivor_run_swim()", "\nsurvivor_run_swim()", 40,
        "\ntwo_help(){self endon(\"death\");self endon(\"being saved\");self endon(\"got tired\");while(!flag(\"saver_ready\"+self.side))wait .05;p=two_s2(\"pby_\"+self.side+\"gun\");"
#ifdef WAWSS_TEST
        "two_say(\"SAVE \"+self.side+\" \"+(p==level.player));"
#endif
        "h=p two_t(\"right\",450,300);h SetText(&\"PBY_FLY_RESCUE\");self thread two_help2(h);while(isdefined(h)){h.alpha=1;if(p==level.player&&flag(\"turret_hud\"))h.alpha=0;wait .05;}}\n"
        "two_help2(h){self waittill_any(\"death\",\"being saved\",\"got tired\");h destroy();}\n"
        // The mission's ways to swim are all on the right. Those on the left swim by themselves, straight to the window, and wait off, some nearer and some farther, while another one holds on there. They set out one after the other, or they would stand in line.
        "two_sw(q,m){if(isdefined(self.sw_t)&&gettime()<self.sw_t)return;x=level.scr_anim[\"survivor\"][\"swim_far\"][0];self animscripted(\"two_sw\",self two_z0(),(0,vectortoangles(q-self.origin)[1],0),x);t=int(getanimlength(x)*1000)-50;if(isdefined(m)&&t>m)t=m;self.sw_t=gettime()+t;}\n"
        "two_stop(){if(isdefined(self.sw_t))self stopanimscripted();self.sw_t=undefined;}\n"
        "two_swim(){self endon(\"death\");self endon(\"being saved\");t=\"tag_blister_left_rescue\";if(!isdefined(level.two_q))level.two_q=0;k=level.two_q%6;level.two_q++;w=430+(k%3)*190+randomint(120);u=(k%4-1.5)*200;wait(.2+k*4.5+randomint(3));while(!isdefined(self.hanging_on)&&!isdefined(self.fell)){wait .05;"
        "q=getstartorigin(self.plane gettagorigin(t),self.plane gettagangles(t),level.scr_anim[\"survivor\"][\"rescue_in_left\"]);d=distance2d(self.origin,q);if(flag(\"rescue_readyleft\")){if(d<w){"
        "two_stop();self.goalradius=32;self notify(\"goal\");while(self.goalradius!=24)wait .05;continue;}}else if(d<120){"
#ifdef WAWSS_TEST
        "two_say(\"THERE \"+int(d));"
#endif
        "two_stop();self notify(\"goal\");return;}m=1500;if(d<700)m=600;if(d>500)q=q+anglestoforward(self.plane.angles)*u;two_sw(q,m);}}\n"
        // and those who are only there to be seen swim about far out
        "two_far(){self endon(\"death\");self.exception[\"stop_immediate\"]=::two_idle;self notify(\"stop treading\");self stopanimscripted();while(!isdefined(self.fell)){wait .05;v=level.plane_a.origin;q=v;if(distance2d(v,self.origin)<1200)q=self.origin+(0,3000,0);two_sw(q,9999);}}\n"
        // Who has nothing to do would stand there as if with a rifle: they tread water.
        "two_z0(){z=self.origin[2];if(z>-15&&!isdefined(self.rescue_tag))z=-15;return(self.origin[0],self.origin[1],z);}\n"  // some come from above, and would swim up there
        // Between two animations of a scene nobody has anything to do for a moment, either: only who still has nothing a little later, and never one at the boat or with a shark.
        "two_shot(){self endon(\"being saved\");self endon(\"got tired\");s=self.side;self waittill(\"death\");if(isdefined(self))self unlink();flag_clear(\"rescue_ready\"+s);flag_clear(\"saver_ready\"+s);"
#ifdef WAWSS_TEST
        "two_say(\"SHOT OFF \"+s);"
#endif
        "}\n"
        "two_cry(){self endon(\"death\");self endon(\"two_end\");while(1)self two_an(\"wave_0\");}\n"
        "two_end(){self endon(\"death\");self anim_single_solo(self,\"shark\");self hide();}\n"
        "two_idle(){self endon(\"killanimscript\");wait .15;if(isdefined(self.rescue_tag)||isdefined(self.fell))return;while(1){a=\"wave_0\";if(randomint(3)==0)a=\"float_\"+randomint(4);a=level.scr_anim[\"survivor\"][a];self animscripted(\"two_idle\",self two_z0(),self.angles,a);wait(getanimlength(a));if(isdefined(self.rescue_tag)||isdefined(self.fell))return;}}\n"
        // An animation that is cut short returns at once, and the loops of the mission then went round without end: the game stood still for a moment.
        "two_an(a){t=gettime();self anim_single_solo(self,a);if(gettime()==t)wait .1;}\n"
        // now and then a shark takes one of those who only swim about, not too far away and not too close
        "two_hunt(){a=getentarray(\"ambient_rescue_1_0\",\"targetname\");for(i=0;i<a.size;i++){a[i].origin=(25600+i*150,-31300-i*450,72);if(i>2)a[i].origin=(21600-i*60,-29700-i*500,72);}level.plane_a waittill(\"guy_start_swimming\");wait 1;a=level.amb_surv_group_1;for(i=0;i<a.size;i++)if(isalive(a[i]))a[i] thread two_far();for(n=0;n<20;n++){wait(11+randomint(6));if(!isdefined(level.amb_surv_group_1))continue;a=level.amb_surv_group_1;g=level.two_none;d=1900;for(i=0;i<a.size;i++)if(isalive(a[i])&&!isdefined(a[i].fell)&&distance2d(a[i].origin,level.plane_a.origin)<d){g=a[i];d=distance2d(g.origin,level.plane_a.origin);}"
        "if(!isdefined(g)||d<600||d>=1900||!isalive(g))continue;g.fell=true;g.side=\"right\";"
#ifdef WAWSS_TEST
        "two_say(\"HUNT \"+int(d)+\" z \"+int(g.origin[2]));"
#endif
        "level thread two_jaw(g,g.origin);}}\n"
        "survivor_run_swim()");
    script_swap(text, "level thread event4_rescue_1_ambient_flee_pt();", "();", 60, "");  // they stay where they are
    // What the sailors shout: the mission gives four lines of six the same number, and all five of those who are safe, so that the same few are heard over and over.
    int shouts = 0;
    if (char* shout = strstr(text, "\nsurvivor_shout()")) {
      const char* const lines[] = {"580A_USR1", "581A_USR3"};  // the first number 2 has no sound, the second may take its place
      for (int i = 0; i < 2; i++) {
        char from[60], to[60];
        snprintf(from, sizeof from, "hanging_yell[2] = \"PBY1_IGD_%s\"", lines[i]), snprintf(to, sizeof to, "hanging_yell[%d] = \"PBY1_IGD_%s\"", i + 3, lines[i]);
        shouts += script_swap(shout, from, from, 80, to);
      }
      const char* const safe[] = {"574A_USR1", "575A_USR2", "576A_USR3", "578A_USR2"};
      for (int i = 0; i < 4; i++) {
        char from[60], to[60];
        snprintf(from, sizeof from, "made_it_inside[0] = \"PBY1_IGD_%s\"", safe[i]), snprintf(to, sizeof to, "made_it_inside[%d] = \"PBY1_IGD_%s\"", i + 1, safe[i]);
        shouts += script_swap(shout, from, from, 80, to);
      }
      // Who hangs on shouts what the swimmers shout, too; and what was among the last five is not heard again.
      shouts += script_swap(shout, "hanging_yell[4] = \"PBY1_IGD_581A_USR3\";", ";", 80, "hanging_yell[4] = \"PBY1_IGD_581A_USR3\";for(k=0;k<redshirt_yell.size;k++)hanging_yell[hanging_yell.size]=redshirt_yell[k];");
      shouts += script_swap(strstr(text, "\nplay_survivor_yell("), "{", "{", 10, "{if(!isdefined(level.yells))level.yells=[];y=[];for(k=0;k<level.yells.size;k++){if(level.yells[k]==sound_ref)return;if(k||level.yells.size<5)y[y.size]=level.yells[k];}y[y.size]=sound_ref;level.yells=y;");
      shouts += script_every(text, "\nsurvivor_shout()", "\nsurvivor_dialogue_inside()", "RandomFloatRange(2,3)", "RandomFloatRange(4,8)");  // there are two to hear now
    }
    // Those who wait for their place: never round and round without a pause, as when their animation cannot play.
    script_swap(strstr(text, "\nsurvivor_watch_for_goal()"), "self waittill(\"goal\");\r\n\t}", "}", 60, "self waittill(\"goal\");wait .1;}");
    // how deep he swims: the shark takes him there, not at its own height
    script_swap(text, "flag_set( \"rescue_ready\"+self.side );", ";", 60, "self.swim_z=self.origin[2];flag_set(\"rescue_ready\"+self.side);");
    const bool swim = script_swap(strstr(text, "\nsurvivor_init("), "self thread survivor_watch_for_goal();", ";", 60, "self thread survivor_watch_for_goal();if(self.side==\"left\")self thread two_swim();");
    int loops = 0;
    for (const char* a : {"\"float_\" + random_int", "\"float_\" + rand", "\"wave_\" + rand"}) {
      char from[80], to[80];
      snprintf(from, sizeof from, "self anim_single_solo(self, %s);", a), snprintf(to, sizeof to, "self two_an(%s);", a), loops += script_swap(text, from, from, 80, to);
    }
    loops += script_swap(text, "self.plane anim_single_solo(self, self.loop_anim, self.rescue_tag);", ";", 90, "t=gettime();self.plane anim_single_solo(self,self.loop_anim,self.rescue_tag);if(gettime()==t)wait .1;");
    // At the end of a rescue the mission does away with everybody: but who holds on just then, or is in the jaws of a shark, plays his scene to its end.
    const bool gone = script_swap(strstr(text, "\nevent4_cleanup_swimmers( _guy_array"), "if(IsDefined(_guy_array[i]))", "))", 60, "if(IsDefined(_guy_array[i])&&!isdefined(_guy_array[i].rescue_tag))");
    // The boats may shoot who holds on: he falls off, and his place is free for the next one. Nothing of him may go on to wait for a rescue.
    const bool holds = script_swap(strstr(text, "\nsurvivor_hang_on()"), "self LinkTo(self.plane, self.rescue_tag);", ";", 60, "self thread two_shot();self LinkTo(self.plane, self.rescue_tag);") &&
        script_swap(strstr(text, "\nrescue_scenario()"), "self endon(\"got tired\");", ";", 60, "self endon(\"got tired\");self endon(\"death\");") &&
        script_swap(strstr(text, "\nsurvivor_fall_timer("), "self endon(\"being saved\");", ";", 60, "self endon(\"being saved\");self endon(\"death\");");
    const bool off = script_swap(strstr(text, "\nspawn_and_path_a_ptboat("), "the_ptboat PlayLoopSound(\"pt_engines\");", ";", 60, "the_ptboat PlayLoopSound(\"pt_engines\");the_ptboat thread two_off();");
    // The mission puts the sailors into the water when the boat is nearly there, which the one at the left gun sees. They are there from afar.
    char* landing = strstr(text, "level thread maps\\pby_fly_fx::fog_for_rescue();");
    const bool early = landing && script_swap(landing, "level thread rescue_scene_init_1();", ";", 60, "") &&
        script_swap(landing, "level.plane_a waittill(\"slowing_down\");", ";", 60, "level.plane_a waittill(\"speeding_up\");") &&
        script_swap(landing, "fog_for_rescue();", ";", 40, "fog_for_rescue();level thread two_early();");
    // The mission lets a sailor burst wherever he ends, also all that are left over after a rescue: water that bleeds with nobody there. Who is shot floats and sinks,
    // who is left over swims on. Those who wait swim round instead of treading water, and nobody waves the three ways that lift him out of it.
    char* burst = strstr(text, "\nsurvivor_burst()");
    char* left_over = strstr(text, "\nevent4_cleanup_swimmers(");
    char* waiting = strstr(text, "\nsurvivor_watch_for_goal()");
    bool alive = burst && script_swap(burst, "position = self GetTagOrigin(\"tag_eye\");", ";", 60, "if(!isdefined(self)||isdefined(self.quiet)||isdefined(self.fell))return;position = self GetTagOrigin(\"tag_eye\");level thread two_float(self);");
    left_over = strstr(text, "\nevent4_cleanup_swimmers(");
    alive = left_over && script_swap(left_over, "_guy_array[i] DoDamage(_guy_array[i].health + 1000, _guy_array[i].origin);", ";", 100, "_guy_array[i] two_leave();") && alive;
    waiting = strstr(text, "\nsurvivor_watch_for_goal()");
    alive = waiting && script_swap(waiting, "two_an(\"float_\" + random_int);", ";", 60, "two_lap();") && alive;
    waiting = strstr(text, "\nsurvivor_wave()");
    alive = waiting && script_swap(waiting, "two_an(\"float_\" + rand);", ";", 60, "two_lap();") && alive;
    waiting = strstr(text, "\nsurvivor_wave()");
    alive = waiting && script_swap(waiting, "two_an(\"wave_\" + rand);", ";", 60, "two_an(\"wave_0\");") && alive;
    // Fifteen more only ever tread water: they swim, too.
    char* tread = strstr(text, "\nevent4_drowning_drones()");
    const bool swimmers = tread && script_swap(tread, "thread maps\\_drone::drone_tread_water_idle();", ";", 60, "thread two_drone();");
    const bool z5 = script_swap(text, "flag_init( \"rescue_ready\" );", "flag_init( \"rescue_ready\" );", 60, "a=strtok(\"rescue_readyleft rescue_readyright saver_readyleft saver_readyright rescue_ready\",\" \");for(i=0;i<a.size;i++)flag_init(a[i]);") && sides == 8 && hud && swim && loops == 4 && gone && holds && off && early && swimmers && alive;
    // Player 2 is told where to go, too, and presses for themselves; after ten seconds (the mission gives three) they go anyway, as player 1 does, and before player 1 gets to their gun.
    const bool w = script_swap(text, "/*\r\n\tlevel.scr_anim[\"fletcher\"]", "*/\r\n}", 1500,
        "}\ntwo_w(s){f=\"pby_frontgun\";t=&\"PBY_FLY_SWITCH_REAR\";if(s==f)t=&\"PBY_FLY_SWITCH_FRONT\";if(s==\"pby_leftgun\")t=&\"PBY_FLY_SWITCH_LEFT\";if(s==\"pby_rightgun\")t=&\"PBY_FLY_SWITCH_RIGHT\";"
        "q=level.player;c=self.current_seat;while(s!=f&&q.current_seat==s&&!q.in_transition&&two_a(q)!=c)wait .05;h=two_t(\"right\",450,220);h SetText(t);k=two_t(\"left\",450,220);"
        "j=0;for(i=0;i<120&&j<30&&!self UseButtonPressed();i++){if(q.in_transition&&q.wanted_seat==c)j++;if(i%20==0)k SetText(\" (\"+(6-i/20)+\") \");wait .05;}h destroy();k destroy();}\n"
        // where player 1 is, goes, or is told to go
        "two_a(q){if(isdefined(q.two_f))return q.current_seat;if(q.in_transition)return q.wanted_seat;if(isdefined(q.need_to_switch)&&q.need_to_switch)return q.required_seat;return q.current_seat;}\n"
        "two_i(e,t){h=two_t(e.alignX,e.x,e.y);h.alignY=e.alignY;h.horzAlign=e.horzAlign;h.vertAlign=e.vertAlign;h.foreground=true;h.fontScale=e.fontScale;h SetText(t);h.alpha=0;h FadeOverTime(1.2);h.alpha=1;"
        "while(isdefined(e))wait .05;h destroy();}");
    const bool h1 = script_swap(text, "if(!IsDefined(level.switch_text))", "level.switch_text.x = 450;", 200, "if(!isdefined(level.switch_text)){level.switch_text=newclienthudelem(self);}level.switch_text.x=450;");
    const bool h2 = script_swap(text, "if(!IsDefined(level.switch_time_text))", "level.switch_time_text.x = 450;", 200,
                                "if(!isdefined(level.switch_time_text)){level.switch_time_text=newclienthudelem(self);}level.switch_time_text.x=450;");
    const bool m = script_swap(text, "level.ads_remind_text SetText( str_ref );", "wait(5);", 80, "level.ads_remind_text SetText(\"\");two_m(str_ref);");
    // The mission lets the cannon follow the sight for 15 degrees only, and never upwards: at the ships below and the planes above it shot past whatever one aimed at.
    const bool follows = script_swap(text, "Clamp( pitch_to_use, 0, 15 )", ")", 60, "Clamp( pitch_to_use, -40, 60 )") && script_swap(text, "Clamp( yaw_to_use, -15, 15 )", ")", 60, "Clamp( yaw_to_use, -60, 60 )");
    if (!follows) logf("Black Cats: the cannon keeps its narrow way");
    int cannon = 0;  // the cannon belongs to whoever sits at the front gun
    if (char* f = strstr(text, "\nplayer_controlled_20mm_cannon()"))
      if (const char* end = strstr(f, "\nClamp("))
        for (char* p = f; (p = strstr(p, "level.player")) && p < end; cannon++) memcpy(p, "level.two_q ", 12);
    // Player 2 can be hurt as player 1 is: by what hits the boat at their gun, as often, and by everything while player 1 can (the glass is gone then, which the mission has a flag for). If they fall, the mission is lost, with the same scene (on_down() in wawss.cpp: nobody waits for help here).
    const bool x = script_swap(text, "event4_rescue_zeros()", "\r\n}\r\n", 2000,
        // seen by one player only, and not from the inside: there is one way through the boat, and both take it at the same time
        "two_k3(q){while(1){wait .05;if(distance(q geteye(),self gettagorigin(\"j_head\"))<13)self setinvisibletoplayer(q);else self setvisibletoplayer(q);}}\r\n"
        "two_b(p){v=level.plane_a;while(!isdefined(v.engineer2))wait .05;q=level.player;q hide();p hide();v.engineer thread two_k3(q);v.engineer2 thread two_k3(p);v.engineer thread two_p(p);v.engineer2 thread two_p(q);}\r\n"
        "two_x(e,s){n=0;while(1){level.plane_a waittill(e,a);if(self.current_seat!=s||self.in_transition||!isdefined(a))continue;n++;if(n<level.bullet_hits_before_swap)continue;n=0;self two_y(a.origin);}}\r\n"
        "two_y(o){if(self.health<=0)return;self DisableInvulnerability();self DoDamage(level.damage_transfered_to_player,o);wait .05;if(self.health>0)self EnableInvulnerability();}\r\n"
        "two_z(){self thread two_x(\"pby_nose_damage\",\"pby_frontgun\");self thread two_x(\"pby_ltgun_damage\",\"pby_leftgun\");self thread two_x(\"pby_rtgun_damage\",\"pby_rightgun\");self thread two_x(\"pby_tail_damage\",\"pby_backgun\");"
        "self thread player_death_off_turret();"
#ifdef WAWSS_TEST
        "self thread two_t2();"
#endif
        "self endon(\"death\");while(1){wait .2;if(flag(\"ok_to_shoot_at_player\"))self DisableInvulnerability();else self EnableInvulnerability();}}\r\n"
#ifdef WAWSS_TEST
        "two_t2(){while(1){wait .5;if(getdvar(\"two_safe\")==\"1\"){a=get_players();for(i=0;i<2;i++){a[i].maxhealth=99999;a[i].health=99999;}}h=getdvarint(\"two_hurt\");if(h>0&&h<3){setdvar(\"two_hurt\",\"0\");p=get_players()[h-1];two_say(\"HURT \"+h+\" \"+p.health);p disableinvulnerability();p dodamage(1000,p.origin+(0,300,50));wait .05;two_say(\"HEALTH \"+p.health);}}}\r\n"
#endif
    );
    // The cannon stays at the front gun, for whoever sits there: at a side gun there is none to be seen. Planes for player 2: the attacks from behind that the mission knows,
    // past the side player 2 sits at, while player 1 has the front gun for those that come from ahead.
    const bool y = script_swap(text, "play_radio_nav_switch(", "\r\n}\r\n", 2000,
        "two_v(z,p){if(isdefined(level.two_n)||!isdefined(level.two_s)||level.two_s!=1)return;wait 3;if(!isdefined(z)||two_z2()>7)return;v=level.plane_a;s=get_players()[1].current_seat;"
        "y=angleclamp180(vectortoangles(z.origin-v.origin)[1]-v.angles[1]);if(s==\"pby_rightgun\")y=0-y;if(y<35||y>150||!issubstr(\"pby_leftgun pby_rightgun\",s))return;level.two_n=1;spawn_and_path_a_zero(p,true,true);level.two_n=undefined;"
#ifdef WAWSS_TEST
        "two_say(\"ZERO \"+int(y));"
#endif
        "}\r\n");
    const bool g = script_swap(text, "play_engineer_anim(", "\r\n}\r\n", 2000,
        "two_h(o,y){h=spawn(\"script_model\",self.origin);h setmodel(\"tag_origin\");h linkto(self,\"tag_engineer\",o,(0,y,0));return h;}\r\n"
        "two_r(a,r,t,h){x=two_x2(a);v=level.plane_a;n=\"tag_engineer\";if(isdefined(h)){v=h;n=\"tag_origin\";}self linkto(v,n,(0,0,0),(0,0,0));self animscripted(\"two\",v gettagorigin(n),v gettagangles(n),x);self setflaggedanimknobrestart(\"two\",x,1,0,r);if(t>0)self setanimtime(x,t);return getanimlength(x);}\r\n"
        "two_g(){self EnableInvulnerability();self AllowCrouch(false);self AllowProne(false);self.save_anim=false;level thread two_b(self);self thread two_z();self thread two_s4();"
#ifdef WAWSS_TEST
        "if(getdvar(\"two_log\")!=\"\")level thread two_e();"
#endif
        "}\r\n");
    // Bodies for the other player to see. The mission has a second gunner, Laughlin, with movements for the guns and for most ways between them. He is player 2 now, and a second one of him is
    // player 1; each is seen only by the other player, does what that player does, and needs as long for a way as they do. Their own bodies stood there with twisted arms.
    const bool j1 = script_swap(text, "//-- Engineer (aka the gunner)", "engineer_spawner Delete();", 900,
        "s=GetEnt(self.plane_name+\"_engineer\",\"targetname\");s.count=2;self.engineer=self two_j(s);self thread two_q(s);");
    // (the mission sends him somewhere at each of player 1's gun changes)
    const bool j5 = script_swap(text, "level.gunner_anim_count++;", "if(scripted_anim == \"none\")", 60, "if(1)");
    const bool j2 = script_swap(text, "pby_ventral_open(", "\r\n}\r\n", 2000,
        // (one spawner makes one body in a frame; a body is drawn at the tag it hangs on, whatever the offset, hence two more places to hang it on)
        "two_q(s){self.two_1=self two_h((235,0,0),0);self.two_2=self two_h((197,-175,0),-90);wait .1;self.engineer2=self two_j(s);s Delete();}\r\n"
        "two_j(s){e=s StalingradSpawn();e LinkTo(self,\"tag_engineer\",(0,0,0),(0,0,0));e.animname=\"engineer\";e thread magic_bullet_shield();e animscripts\\shared::placeWeaponOn(e.weapon,\"none\");e.drawoncompass=0;e.name=undefined;return e;}\r\n"
        "two_f(w){switch(w){case \"frontleft\":case \"frontright\":return \"pass ftol\";case \"frontback\":return \"pass pass\";case \"leftfront\":case \"rightfront\":return \"ltof\";case \"leftright\":return \"ltor\";case \"leftback\":case \"rightback\":return \"ltov\";case \"backfront\":return \"vtof ltof\";case \"backleft\":case \"backright\":return \"vtof\";}return \"\";}\r\n");
    // The story's Zeros come to player 1's gun. One that passes on player 2's side has a wingman three seconds behind.
    const bool j6 = script_swap(strstr(text, "\nspawn_and_path_a_zero(") ? strstr(text, "\nspawn_and_path_a_zero(") : text, "//plane thread spawn_and_attach_shark();", "//plane thread spawn_and_attach_shark();", 60, "level thread two_v(plane,path);");
    // The rescue: the sailors come from the right first, then from the left. Who sits there gets the words and the button.
    const bool k1 = script_swap(text, "event4_ptboat_save_second_guy(", "\r\n}\r\n", 2000,
        // A boat leaves the people in the water alone until a gun at the side can reach it (50 degrees off the nose), and six seconds more. Until then it shoots at the flying boat.
        "two_aim(){v=level.plane_a;while(vectordot(anglestoforward(v.angles),vectornormalize(self.origin-v.origin))>.55||distance(self.origin,v.origin)>4500)wait .2;wait 6;}\r\n"
        "\r\n");
    const bool k2 = script_swap(text, "event4_ptboat_save_third_guy(", "\r\n}\r\n", 2000,
        "two_s2(w){a=get_players();for(i=0;i<a.size;i++)if(isdefined(a[i].current_seat)&&a[i].current_seat==w)return a[i];return level.two_none;}\r\n"
        "two_s4(){while(1){wait .05;"
#ifdef WAWSS_TEST
        "if(self usebuttonpressed())two_say(\"USE \"+self.in_transition);"
#endif
        "if(isdefined(self.in_saving_position)&&self.in_saving_position&&self usebuttonpressed()&&!self.in_transition){self.in_saving_position=false;self notify(\"perform_save\");wait 2;}}}\r\n");
    const bool k4 = script_swap(text, "if(level.player.current_seat == seat_wanted)", "return level.undef;", 200, "return two_s2(seat_wanted);");
    const bool j3 = script_swap(text, "zero_strafe_getaway_part_1(", "\r\n}\r\n", 2000,
        "two_p(q){f=\"\";while(1){if(q.in_transition&&f!=\"\"){while(isdefined(q.two_f)&&!isdefined(q.two_bk))wait .05;t=two_u(q.wanted_seat);if(isdefined(q.two_bk)){t=\"right\";}k=strtok(two_f(f+t),\" \");n=0;for(i=0;i<k.size;i++)n+=getanimlength(two_x2(k[i]));r=n/two_len(f,t);"
        "for(i=0;i<k.size&&q.in_transition;i++){o=undefined;if(f==\"front\"&&i==0)o=level.plane_a.two_1;self two_r(k[i],r,(k.size-1)*i*.4*(k[i]==\"ltof\"),o);self two_w2(q,two_x2(k[i]),r,two_ord(t)-two_ord(f));}if(f==\"right\"&&t==\"left\"||isdefined(q.two_bk))self two_rl(q);while(q.in_transition)wait .05;}"
        "f=two_u(q.current_seat);a=\"look_loop\";o=undefined;if(f==\"left\")a=\"firelloop\";if(f==\"back\")a=\"firev\";if(f==\"front\"){a=\"firelloop\";o=level.plane_a.two_2;}l=self two_r(a,1,0,o);t=0;while(!q.in_transition&&t<l){wait .05;t+=.05;}}}\r\n");
    const bool j4 = script_swap(text, "ptboat_test_run(", "\r\n}\r\n", 2000,
        "two_len(f,t){if(f==\"back\")f=\"rear\";if(t==\"back\")t=\"rear\";return getanimlength(level.scr_anim[\"player_hands\"][\"pby_\"+f+\"_to_\"+t]);}\r\n"
        "two_u(s){if(s==\"pby_frontgun\")return \"front\";if(s==\"pby_leftgun\")return \"left\";if(s==\"pby_backgun\")return \"back\";return \"right\";}\r\n"
        "two_z2(){a=getentarray(\"script_vehicle\",\"classname\");z=0;for(i=0;i<a.size;i++)if(isdefined(a[i].vehicletype)&&a[i].vehicletype==\"zero\"&&a[i].health>0)z++;return z;}\r\n"
        // The body keeps up with the player it stands for: faster while it is behind, slower while it is ahead (it was up to three metres behind on the way to the front).
        "two_ord(s){if(s==\"front\")return 2;if(s==\"back\")return 0;return 1;}\r\n"
        "two_w2(q,x,r,d){l=getanimlength(x);if(d==0){wait l/r-.1;return;}if(d>0)d=1;else d=-1;v=level.plane_a;n=0;while(q.in_transition&&self getanimtime(x)<.97&&n<l*60){n++;g=vectordot(q geteye()-self gettagorigin(\"j_head\"),anglestoforward(v.angles))*d;c=r*(1+g/40);if(abs(g)>100)c=r;if(c<.15)c=.15;if(c>3.5)c=3.5;self setflaggedanimknob(\"two\",x,1,0,c);wait .05;}}\r\n"
        // from the right window to the left one there is no movement: the one to the right, backwards
        "two_rl(q){x=two_x2(\"ltor\");self two_r(\"ltor\",.01,.98);n=two_len(\"right\",\"left\");for(u=.98;u>0&&q.in_transition;u-=.05/n){self setanimtime(x,u);wait .05;}}\r\n"
        "two_x2(a){x=level.scr_anim[\"engineer\"][a];if(isarray(x))x=x[0];return x;}\r\n");
#ifdef WAWSS_TEST
    // where the enemies are, seen from the boat, every two seconds: degrees to the left of the nose, how far, how much higher
    logf("the list of enemies: %d", script_swap(text, "play_legs_anim(", "\r\n}\r\n", 1500,
        "two_e(){q=level.player;v=level.plane_a;while(!isdefined(v.engineer2)||get_players().size<2||!isdefined(q.current_seat)||!isdefined(get_players()[1].current_seat))wait .5;level thread two_k();level thread two_dbg();while(1){wait 2;a=getentarray(\"script_vehicle\",\"classname\");n=0;s=\"\";for(i=0;i<a.size;i++){b=a[i];if(b==v||!isdefined(b.vehicletype)||b.health<=0)continue;"
        "d=b.origin-v.origin;l=length(d);if(l>12000)continue;y=angleclamp180(vectortoangles(d)[1]-v.angles[1]);s+=getsubstr(b.vehicletype,0,6)+\" \"+int(y)+\" \"+int(l)+\" \"+int(d[2])+\";\";n++;if(n==3){two_say(\"FOE \"+s);s=\"\";n=0;}}"
        "two_say(\"FOE \"+s+\"P \"+q.current_seat+\" \"+int(v.origin[2])+\" \"+get_players()[1].current_seat);}}\r\n"
        "two_eye(){while(1){wait .5;a=get_players();for(i=0;i<a.size;i++){e=a[i] geteye();g=a[i] getplayerangles();o=a[i].origin;two_say(\"EYE\"+i+\" \"+int(e[0])+\" \"+int(e[1])+\" \"+int(e[2])+\" ang \"+int(g[0])+\" \"+int(g[1])+\" look \"+int(angleclamp180(a[i] two_look()[1]))+\" org \"+int(o[0])+\" \"+int(o[1])+\" \"+int(o[2])+\" v \"+int(level.plane_a.angles[1]));}}}\n"
        "two_near(){level notify(\"two_near\");level endon(\"two_near\");v=level.plane_a;while(1){wait 3;a=getaiarray();for(i=0;i<a.size;i++){g=a[i];if(distance2d(g.origin,v.origin)>380||g.origin[2]<-5)continue;s=\"NEAR \"+g getentitynumber()+\" z\"+int(g.origin[2])+\" h\"+g.health;if(isdefined(g.animname))s+=\" \"+g.animname;if(isdefined(g.side))s+=\" \"+g.side;if(isdefined(g.hanging_on))s+=\" HANG\";if(isdefined(g.fell))s+=\" FELL\";if(isdefined(g.rescued))s+=\" RESCUED\";if(isdefined(g.sw_t))s+=\" SW\";if(isdefined(g.rescue_tag))s+=\" TAG\";if(isdefined(g.activity))s+=\" \"+g.activity;t=v gettagorigin(\"tag_blister_left_rescue\");s+=\" win\"+int(distance(t,g.origin));two_say(s);}}}\n"
        "two_dbg(){level thread two_near();level thread two_eye();while(1){wait 4;g=level.survivors_group_1;if(isdefined(level.survivors_group_2))g=level.survivors_group_2;if(!isdefined(g))continue;s=\"SWIM\";for(i=0;i<g.size;i++)if(isalive(g[i])){d=0;if(isdefined(g[i].goal_pos))d=int(distance2d(g[i].origin,g[i].goal_pos));s+=\" \"+i+getsubstr(g[i].side,0,1)+d;if(g[i].origin[2]>0)s+=\"UP\";}two_say(s+\" \"+flag(\"rescue_ready\")+flag(\"saver_ready\"));}}\r\n"
        "two_k(){v=level.plane_a;while(1){wait .5;s=\"BODY\";a=get_players();for(i=0;i<2;i++){e=v.engineer;if(i==0)e=v.engineer2;d=e.origin-v gettagorigin(\"tag_engineer\");s+=\" \"+a[i].current_seat+a[i].in_transition+\" \"+int(vectordot(d,anglestoforward(v.angles)))+\" head \"+int(vectordot(e gettagorigin(\"j_head\")-v gettagorigin(\"tag_engineer\"),anglestoforward(v.angles)))+\" cam \"+int(vectordot(a[i] geteye()-v gettagorigin(\"tag_engineer\"),anglestoforward(v.angles)));}two_say(s);}}\r\n"));
#endif
#ifdef WAWSS_TEST
    if (FILE* f = fopen(getenv("WAWSS_DUMP") ? getenv("WAWSS_DUMP") : "nul", "wb")) fwrite(text, 1, strlen(text), f), fclose(f);
#endif
    logf("Black Cats for two: %d %d, glide %d %d, bodies %d, cannon %d %d, own button %d %d %d, health %d, cannon and planes %d %d, bodies %d %d %d %d %d, wingmen %d, sailors %d %d %d, ten seconds %d, stay %d, boats %d %d %d %d, prompt %d, water %d, tough %d, sharks %d, fair %d, jaws %d %d %d, shouts %d", a, b, c, d, e, m, cannon, w, h1, h2, x, y, g, j1, j2, j3, j4, j5, j6, k1, k2, k4, w10, w11, z1, z2, z3, z4, z5, z6, z7, z8, z9, z10, z11, z12, shouts);
  }
  // A script that takes health from a player takes it from their full health, too. For the Wunderwaffe, fired at one's own feet, nobody had thought
  // of that: from then on health came back only up to what was left, with or without Juggernog.
  if (strstr(text, "tesla_pvp_thread()") && strstr(text, "\"weapon_pvp_attack\""))
    logf("the Wunderwaffe and one's own health: %s", script_swap(text, "if ( self.health - damage < 1 )", "self.health -= damage;\r\n\t\t\t}", 160,
         "full = self.maxhealth; if(self.health-damage<1)self.health=1;else self.health-=damage;self.maxhealth=full;") ? "ok" : "not as expected");
  // With two players and many zombies near, a character is to shout ("vox_oh_shit"). A map without such a sound has an empty list then, which only an assert looks at (nothing in the
  // finished game), and array_remove() below never ends with it: the game stood still for 2.5 seconds, until it ended the script (0x6962e8), over and over.
  if (strstr(text, "create_and_play_dialog(") && strstr(text, "assertex( num_variants > 0"))
    logf("voices a map does not have: %s", script_swap(text, "assertex( num_variants > 0", ");", 160, "if( num_variants <= 0 ) return;") ? "ok" : "not as expected");
  if (strstr(text, "array_remove( ents, remover, keepArrayKeys )"))
    if (char* const a = strstr(text, "\narray_remove( ents, remover, keepArrayKeys )"))
      logf("lists that are not there: %s", script_swap(a, "newents = [];", "// if this array is a simple numbered array", 120, "newents = [];if(!isdefined(ents))return newents;//") ? "ok" : "not as expected");
  // Shi No Mori: looks for a player in a list they are not in yet, without a wait. Its display of names and points was ended for that player, and the game stood still for 2.5 seconds.
  if (strstr(text, "get_player_array( player_0 )") && strstr(text, "while( players[ 0 ] != player_0 )"))
    logf("the points display of Shi No Mori: %s", script_swap(strstr(text, "get_player_array( player_0 )\r") ? strstr(text, "get_player_array( player_0 )\r") : text, "players = get_players();", "players = array_randomize( players );", 200,
         "players=get_players();while(players[0]!=player_0){wait .05;players=array_randomize(get_players());}") ? "ok" : "not as expected");
  // Nuketown (zm_nuked) was published with a help for makers of maps switched on: "replace all specular maps with .. gray". Hands, guns and cars shone like chrome, white in the sun.
  for (char* p = text; (p = strstr(p, "\"r_specularMap\", 3")); p++)
    p[17] = '1', logf("everything like chrome (r_specularMap): put right");
  // Backlot: player 2 is there before they have points, "none" counts as 45000 of them, and the challenge was theirs at once (with a wait of 2.5 seconds, as its flag did not exist yet).
  if (strstr(text, "if(self.score_total >= level.zombie_vars[\"points_challenge\"])"))
    logf("the points challenge of Backlot: %s", script_swap(text, "if(self.score_total >= level.zombie_vars[\"points_challenge\"])", "flag_set(\"points_complete\");", 600,
         "if(isdefined(self.score_total)&&self.score_total>=level.zombie_vars[\"points_challenge\"]){self iPrintLnBold(\"^2Points Challenge Complete!\");"
         "iPrintLn(self.playername+\" completed the points challenge!\");self playsound(\"flytrap_hit\");flag_set(\"points_complete\");") ? "ok" : "not as expected");
  // A banzai attacker throws the player to the ground, who can still win with a stab: only with one player ("get_players().size > 1" in may_knockdown). In a mission for two it
  // happens to both, each with their own view. Not to one who is down already: another attacker can do that within the half second before the knock-down, and the one lying there was stuck in the scene, sunk into the floor.
  if (g_splitMission && strstr(text, "may_knockdown( attacker, player )") && strstr(text, "get_players().size > 1"))
    logf("banzai attackers knock down in a mission for two: %s", script_swap(text, "if ( get_players().size > 1 )", "return false;", 60, "if(isdefined(player.revivetrigger))return 0;") ? "ok" : "not as expected");
  // Nothing can hurt the attacker while the two wrestle (made for one player). The other player can get them out of it at any moment: whoever hits his body with a shot, or stabs at him
  // close by, kills him, and the script then frees the one held as it does whenever an attacker dies.
  if (g_splitMission && strstr(text, "banzai_last_stand( attacker, player )\r\n{")) {
    static char* const room = static_cast<char*>(VirtualAlloc(nullptr, kRoomy, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (room && strlen(text) < kRoomy / 4 * 3) text = g_roomy = strcpy(room, text);
    logf("the other player can shoot a banzai attacker off: %s",
         script_swap(text, "if ( !allow_mashing() )\r\n\t{\r\n\t\tplayer.banzaiAttackedTooEarly = false;", "thread record_early_attacks( attacker, player );\r\n\t}", 260,
                     "level thread two_help(attacker,player);") &&
         script_swap(text, "banzai_last_stand( attacker, player )\r\n{", "\r\n\t\twait( 0.05 );\r\n\t}\r\n}", 1500,
                     "two_up(a){l=60;x=strtok(\"j_ball_le j_ball_ri j_mainroot j_head\",\" \");for(i=0;i<4;i++){c=a gettagorigin(x[i]);d=c[2]-a.origin[2]-2-(i>1)*5;if(d<l)l=d;}if(l<0)l=0;return l;}\r\n"
                     "two_hit(a,q){m=q meleebuttonpressed();w=q getcurrentweapon();u=q getweaponammoclip(w);f=q attackbuttonpressed()&&(u>0||w==\"m2_flamethrower\");"
                     "if(isdefined(q.two_t)&&gettime()-q.two_t<200&&q.two_w==w&&u<q.two_u)f=1;q.two_t=gettime();q.two_w=w;q.two_u=u;"  // a shot between two looks: in slow motion they are far apart
                     "if(!f&&!m)return 0;o=q geteye();v=anglestoforward(q getplayerangles());"
                     "x=strtok(\"j_spine4 j_spinelower j_mainroot j_head j_neck j_shoulder_le j_shoulder_ri j_elbow_le j_elbow_ri j_hip_le j_hip_ri j_knee_le j_knee_ri j_ankle_le j_ankle_ri\",\" \");"
                     "l=two_up(a);z=999;for(i=0;i<x.size;i++){c=a gettagorigin(x[i])-(0,0,l);n=vectordot(c-o,v);d=distance(o+v*n,c);if(n>0&&d<z)z=d;r=12;if(i<3)r=18;"
                     "if(n>0&&((f&&d<r)||(m&&n<110&&d<45))&&bullettracepassed(o,c,false,q))return 1;}"
#ifdef WAWSS_TEST
                     "iprintln(\"missed by \"+z);"
#endif
                     "return 0;}\r\n"
                     "two_help(a,p){a.banzaiKilled=undefined;p.banzaiKilled=undefined;wait .05;while(isalive(a)&&isalive(p)&&p in_banzai_melee()&&!isdefined(a.banzaiKilled)){"
                     "g=get_players();for(k=0;k<g.size;k++)if(g[k]!=p&&isalive(g[k])&&!(g[k] in_banzai_melee())&&two_hit(a,g[k])){"
#ifdef WAWSS_TEST
                     "iprintln(\"shot off\");"
#endif
                     "a setcandamage(true);a do_kill_damage(a geteye(),g[k]);return;}wait .05;}}\r\n"
                     "banzai_last_stand(attacker,player){attacker notify(\"startBanzaiLastStand\");attacker endon(\"endBanzaiLastStand\");level thread showBanzaiHint(player);"
                     "while(player_attacking(player))wait .05;player.attackedBanzai=false;"
                     "while(isalive(attacker)&&isdefined(attacker.inBanzaiMelee)&&attacker.inBanzaiMelee){if(player_attacking(player)){level thread hideBanzaiHint(player);"
                     "player notify(\"timescale_off\");if(delayed_player_success())player.attackedBanzai=true;else last_stand_attacker_failed(attacker,player);return;}wait .05;}}") ? "ok" : "not as expected");
  }
  // Heart of the Reich begins with both players waking up, and blurs the eyes of the first one only.
  if (g_splitMission && strstr(text, "\ngroggy_wakeup()") && strstr(text, "get_players()[0] setblur( blur, duration );")) {
    static char* const room = static_cast<char*>(VirtualAlloc(nullptr, kRoomy, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (room && strlen(text) < kRoomy / 4 * 3) text = g_roomy = strcpy(room, text);
    logf("both wake up with a blur: %s", script_swap(text, "get_players()[0] setblur( blur, duration );", ";", 60, "a=get_players();for(i=0;i<a.size;i++)a[i] setblur(blur,duration);") ? "ok" : "not as expected");
  }
  // Whoever is down hears a heartbeat and little else, but with two at one screen the game leaves the sound as it is ("No busing modifications in split screen"). On the PC
  // getlocalplayers() counts one, and the other player heard nothing but that heart.
  if (match_for_two() && strstr(text, "last_stand_thread(clientNum)"))
    for (int i = 0; i < 2; i++) logf("the sound stays while one is down: %s", script_swap(text, "getlocalplayers().size == 1", "getlocalplayers().size == 1", 60, "getlocalplayers().size == 9") ? "ok" : "not as expected");
  // Everyone but the first player is announced half a second after they have spawned, for the sake of slow connections. Ours has none, and maps take the late word
  // for a second life: in Leviathan player 2 went through the opening twice.
  if (match_for_two() && strstr(text, "self notify( \"spawned_player\" )") && strstr(text, "if( self != get_players()[0] )"))
    logf("player 2 is announced at once: %s", script_swap(text, "if( self != get_players()[0] )", "wait( 0.5 );", 60, "if( 0 )\r\n\t{\r\n\t\twait( 0.5 );") ? "ok" : "not as expected");
  return text;
}

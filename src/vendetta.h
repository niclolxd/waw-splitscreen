// Vendetta is a mission for one: Reznov, a sniper and General Amsel. Its scripts go round all players in many places, but what moves the player (waking up, the beam, the window, the tank, the river),
// arms them or looks at what they do knows one only. For a match for two those places are changed here while the game reads the scripts; its files stay as they are.
#pragma once
struct Change { const char *in, *from, *to, *now; };  // in the function "in" (or anywhere): from "from" up to and including "to"
char* script_room(char* text, int slot) {  // a copy with room, one for each script of the mission
  static char* rooms[9];
  if (!rooms[slot]) rooms[slot] = static_cast<char*>(VirtualAlloc(nullptr, kRoomy, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
  if (!rooms[slot] || strlen(text) > kRoomy / 4 * 3) return nullptr;
  g_roomy = rooms[slot];
  return strcpy(rooms[slot], text);
}
template <size_t N> void script_changes(char* text, const char* what, const Change (&list)[N]) {
  int missing = 0;
  for (const Change& c : list) {
    char place[80];
    snprintf(place, sizeof place, "\n%s(", c.in);
    char* const a = *c.in ? strstr(text, place) : text;
    if (!a || !script_swap(a, c.from, c.to, 1500, c.now)) missing++, logf("Vendetta, %s: not found in %s: %.60s", what, c.in, c.from);
  }
  logf("Vendetta for two, %s: %d of %d", what, int(N) - missing, int(N));
}
int script_all(char* text, const char* from, const char* now) {  // every one
  int n = 0;
  for (char* a = text; (a = strstr(a, from)); a += strlen(now), n++)
    if (!script_swap(a, from, from, 200, now)) break;
  return n;
}
// A dog has thrown one down and the other shoots it (any mission with dogs): the wait for the gun hung on a thing that is gone by then, so the gun stayed away (the next dog
// begins that wait anew). And the hint for the button of the one ended with that of the other, before it had taken itself off the screen.
constexpr Change kDogs[] = {
    {"set_melee_timer", "self thread dog_hint(player);", ";", "player thread dog_hint(player);"},
    {"dog_hint", "level endon ( \"clearing_dog_hint\" );", ";", "player endon(\"clearing_dog_hint\");"},
    {"dog_hint_fade", "level notify ( \"clearing_dog_hint\" );", ";", "player notify(\"clearing_dog_hint\");"},
    {"PlayerView_EndSequence", "delaythread( 3.0, ::player_gets_weapons_back, player );", ";", "player thread player_gets_weapons_back(player);"},
    {"player_gets_weapons_back", "player endon( \"death\" );", ";", "player endon(\"death\");player endon(\"dog_attacks_player\");wait 3;"},
};
constexpr Change kVendetta[] = {
#ifdef WAWSS_TEST
    {"main", "default_start(", "(", "if(getdvar(\"two_start\")!=\"\")setdvar(\"start\",getdvar(\"two_start\"));default_start("},
#endif
    {"main", "get_players()[0] FreezeControls( true );", ";", "get_players()[0] FreezeControls( true );level thread two();"},
    {"fadeOverlay", "get_players()[0] setblur( blur, duration );", ";", "a=get_players();for(i=0;i<a.size;i++)a[i] setblur(blur,duration);"},
    {"tp_to_start", "players = get_players();", ";", "while(get_players().size<2)wait .05;players=get_players();"},
    {"tp_to_start", "event3_players_start = getstructarray(eventname+\"_playerstart\", \"targetname\");", ";", "event3_players_start=two_at(getstructarray(eventname+\"_playerstart\",\"targetname\"));"},
    {"tp_to_start", "get_players()[0] giveweapon(\"mosin_rifle_scoped\");", ";", "two_arm();"},
    {"tp_to_start", "get_players()[0] SwitchToWeapon( \"mosin_rifle_scoped\" );", ";", ""},
    {"main", "level.player thread grenadetoss_is_attacking();", ";", "level thread two_nades();"},
    {"player_in_the_open", "magicbullet (\"mosin_rifle_scoped_noflash\", level.player.origin + (300, -500, 100),level.player geteye());", ";", "magicbullet(\"mosin_rifle_scoped_noflash\",players[i].origin+(300,-500,100),players[i] geteye());"},
    {"player_in_the_open", "level.player.origin + (300, -500, 100) );", ";", "players[i].origin+(300,-500,100));"},
    {"friendly_fire_check", "if (attacker == level.player)", ")", "if(isplayer(attacker))"},
};
constexpr char kVendettaMore[] =
    "\r\ntwo(){"
#ifdef WAWSS_TEST
    "level thread two_test();"
#endif
    "while(get_players().size<2)wait .05;p=get_players()[1];level thread two_dress();if(level.start_point==\"default\"||level.start_point==\"event1b\"||level.start_point==\"event1c\"){if(level.start_point==\"default\")p freezecontrols(true);p setorigin((140,369,10));p setplayerangles((0,179,0));}}\r\n"
    // the starting places the makers used have room for one: the second beside it
    "two_at(a){if(isdefined(a[0])&&!isdefined(a[1])){b=spawnstruct();b.origin=a[0].origin+anglestoright(a[0].angles)*45;b.angles=a[0].angles;a[1]=b;}return a;}\r\n"
    "two_arm(){a=get_players();for(i=0;i<a.size;i++){a[i] giveweapon(\"mosin_rifle_scoped\");a[i] switchtoweapon(\"mosin_rifle_scoped\");}}\r\n"
    // The mission has no body for the player, there was nobody to see it: they look like the other men of the guard (and get the bones a player needs: bones.h).
    "two_dress(){while(1){a=get_players();for(i=0;i<a.size;i++)if(a[i].health>0&&(!isdefined(a[i].two_md)||a[i].model!=a[i].two_md)){a[i] detachall();a[i] character\\char_rus_r_ppsh_forsniper::main();a[i].two_md=a[i].model;}wait 1;}}\r\n"
    // Whoever is down: nobody hunts them, and before a scene that takes both along they get up again.
    "two_dn(){return isdefined(self.revivetrigger);}\r\n"
    "two_raise(){a=get_players();for(i=0;i<a.size;i++)if(a[i] two_dn())a[i] maps\\_laststand::revive_force_revive(a[a.size-1-i]);}\r\n"
    // The sniper's last hit is a real bullet: one goes down, the other can help. What the mission takes away by itself would end it for both. One bullet: for a while after a deadly hit the game lets nobody
    // go down (4 seconds on the easiest difficulty), and more of them only sounded like several shots.
    "two_hit(p,d){e=level.e2sniper;if(!isdefined(e)||!isalive(e))e=level.officer;if(!isdefined(e)||p two_dn())return;if(d<p.health){p dodamage(d,e.origin,e,e);return;}if(p.health>2)p.health=2;v=p geteye();n=vectornormalize(e.origin-v);magicbullet(\"mosin_rifle_scoped\",v+(n[0]*40,n[1]*40,n[2]*40),v);}\r\n"
    "two_2(){a=get_players();if(a.size>1&&a[1].health>0)return a[1];}\r\n"
    "two_nades(){while(get_players().size<2)wait .1;a=get_players();for(i=0;i<a.size;i++){a[i] thread grenadetoss_is_attacking();a[i] thread two_trail();}}\r\n"
    // Where each of them came from, for the other one to be brought along when the way closes behind them.
    "two_trail(){self endon(\"death\");self endon(\"disconnect\");b=self.origin;self.two_o=b;while(1){if(distance(b,self.origin)>55){self.two_o=b;b=self.origin;}wait .1;}}\r\n"
    "two_bring(){p=level.hero two_near();a=get_players();for(i=0;i<a.size;i++)if(a[i]!=p&&a[i].health>0&&isdefined(p.two_o)&&(distance2d(a[i].origin,p.origin)>400||abs(a[i].origin[2]-p.origin[2])>80))a[i] setorigin(p.two_o);}\r\n"
    // Whoever touches it is remembered with it: he gets what the mission has for player 1.
    // A way back that closes waits for the slower one for 8 seconds, then brings them to where the first one was when it closed.
    "two_wall(n,p){if(!isdefined(p)||!isplayer(p))p=level.hero two_near();t=p.origin;for(i=0;i<80;i++){a=get_players();if(distance(a[0].origin,a[1].origin)<100)break;wait .1;}getent(n,\"targetname\") trigger_on();while(distance(p.origin,t)<40)wait .1;a=get_players();for(i=0;i<a.size;i++)if(a[i]!=p&&a[i].health>0&&distance(a[i].origin,p.origin)>100&&distance(a[i].origin,t)>100)a[i] setorigin(t);}\r\n"
    "two_touch(t){a=get_players();t.two_tch=a[0];for(i=0;i<a.size;i++)if(a[i].health>0&&!a[i] two_dn()&&a[i] istouching(t)){t.two_tch=a[i];return true;}return false;}\r\n"
    // Who goes back over the road gets shot: only when both have come over it.
    "two_past(y){a=get_players();for(i=0;i<a.size;i++)if(a[i].origin[1]>y)return false;return true;}\r\n"
    // The hint to crouch or lie down: each has their own, and it goes when they have done it. One for both stayed until they did it at the same moment.
    "two_hint1(s,t){h=newclienthudelem(self);h maps\\sniper_event1::init_results_hudelem(320,160,\"center\",\"bottom\",1.5,1.0);h settext(t);while(isdefined(self)&&self getstance()!=s)wait .2;wait .5;h destroy();level.two_hints--;}\r\n"
    "two_hint(s,t){level.hintelem.alpha=0;a=get_players();level.two_hints=a.size;for(i=0;i<a.size;i++)a[i] thread two_hint1(s,t);while(level.two_hints>0)wait .1;return true;}\r\n"
    "two_fire(){a=get_players();for(i=0;i<a.size;i++)if(a[i] isfiring())return true;return false;}\r\n"
    "two_shot(p){a=get_players();for(i=0;i<a.size;i++)if(a[i].health>0&&!a[i] two_dn()&&a[i] isfiring())return a[i];if(flag(\"player_shotat_sniper\"))p=a[randomint(a.size)];if(p two_dn())p=level.hero two_near();return p;}\r\n"
    "two_blur(b,t){a=get_players();for(i=0;i<a.size;i++)a[i] setblur(b,t);}\r\n"
    "two_shock(s,t){a=get_players();for(i=0;i<a.size;i++)a[i] shellshock(s,t);}\r\n"
    "two_ref(){a=get_players();for(i=0;i<a.size;i++)a[i] playersetgroundreferenceent(level.ground_ref_ent);}\r\n"
    "two_v(){v=(0,0,0);a=get_players();for(i=0;i<a.size;i++){w=a[i] getvelocity();if(length(w)>length(v))v=w;}return v;}\r\n"
    "two_arms(){a=get_players();for(i=0;i<a.size;i++)a[i] setviewmodel(\"viewmodel_rus_guardsinged_arms\");}\r\n"
    "two_w(b){a=get_players();for(i=0;i<a.size;i++)if(b)a[i] enableweapons();else a[i] disableweapons();}\r\n"
    "two_st(s,c,p,j,n){two_raise();a=get_players();for(i=0;i<a.size;i++)a[i] two_s1(s,c,p,j,n);}\r\n"
    "two_s1(s,c,p,j,n){self allowstand(s);self allowcrouch(c);self allowprone(p);self allowjump(j);self setstance(n);}\r\n"
    "two_unseen(p){if(isdefined(p))self setinvisibletoplayer(p);}\r\n"
    "two_quiet(){a=get_players();for(i=0;i<a.size;i++)a[i] thread stealth_checker();}\r\n"
    // The beam: player 2 falls next to player 1, with arms of their own, and Reznov frees both. They lie so close that both touch it, inside each other: neither sees the arms and the body
    // of the other until they are up.
    "two_beam(){two_raise();p=two_2();if(!isdefined(p))return;n=getnode(\"bb_debris_align_node\",\"targetname\");o=spawn(\"script_origin\",n.origin+two_off(\"two_ob\",(0,22,0)));o.angles=n.angles;h=spawn_anim_model(\"player_hands\");h hide();h.two_h=1;h.animname=\"player_hands\";h.origin=o.origin;h.angles=o.angles;"
    "o anim_first_frame_solo(h,\"fall\");p lerp_player_view_to_tag(h,\"tag_player\",.1,1,20,20,10,10);p disableweapons();h show();h two_unseen(level.player);p two_unseen(level.player);level.player two_unseen(p);o anim_single_solo(h,\"fall\");o anim_single_solo(h,\"move\");h delete();p unlink();o delete();a=get_players();for(i=0;i<a.size;i++)a[i] setvisibletoall();}\r\n"
    // The beam burns and shakes player 2 as it does player 1 (shake_player_effect).
    "two_shake(){p=two_2();if(!isdefined(p))return;p playrumbleonentity(\"explosion_generic\");p shellshock(\"tankblast\",2);p setburn(.5);p dodamage(1,p.origin+(0,0,20));wait .5;p dodamage(1,p.origin+(0,0,20));wait 1;p dodamage(1,p.origin+(0,0,20));p setburn(.1);wait 2.7;p setburn(.1);p dodamage(1,p.origin+(0,0,20));}\r\n"
    // Out of the window: half a second after player 1, and beside them on the ground, with the same turns of the head over heels (rollspot 1 to 11). To follow player 1's turns 20 times
    // a second jerked and at times went the long way round.
    "two_jump(){two_raise();p=two_2();if(!isdefined(p))return;a=getstruct(\"jump_spot\",\"targetname\");b=getstruct(\"roll_spot\",\"targetname\");o=two_off(\"two_oj\",(50,0,0));p.two_roll=1;wait .4;p lerp_player_view_to_position(a.origin,a.angles,.2,.7,2,2,2,2,undefined);"
    "p lerp_player_view_to_position(b.origin+o,b.angles,.2,.7,2,2,2,2,undefined);p dodamage(1,p.origin+(0,0,20));p disableweapons();s=spawn(\"script_origin\",b.origin+o);s.angles=b.angles;p playerlinktoabsolute(s);p allowstand(false);p setstance(\"crouch\");"
    "s moveto(s.origin+(0,30,0),.5);t=strtok(\"15 15 20 13 76 63 13 12 11 11 11\",\" \");for(i=1;i<12;i++){if(i==7)s moveto(s.origin+(0,125,0),.5);r=getstruct(\"rollspot\"+i,\"targetname\");x=int(t[i-1])*.01;s rotateto(r.angles,x);wait x;}"
    "p unlink();s delete();a=level.player getplayerangles();p setplayerangles(a);p.two_roll=undefined;wait .1;p setplayerangles(a);}\r\n"
    "two_out(){p=two_2();if(!isdefined(p))return;while(isdefined(p.two_roll))wait .05;p shellshock(\"tankblast\",5);p two_s1(false,false,true,false,\"prone\");p setclientdvar(\"bg_prone_yawcap\",\"15\");p.nopronerotation=true;p shellshock(\"aftermath\",20);"
    "flag_wait(\"friendlies_vignette_go\");wait .1;p enableweapons();p setclientdvar(\"bg_prone_yawcap\",\"85\");p.nopronerotation=false;p allowstand(true);p allowcrouch(true);p allowjump(true);p allowsprint(true);}\r\n"
    // The tank's shot and the river: player 2 beside player 1.
    "two_bub(){for(i=0;i<8;i++){s=spawn(\"script_model\",(self geteye())+(randomint(40)-20,randomint(40)-20,0-randomint(5)));s setmodel(\"tag_origin\");s linkto(self);f=\"limb_bubbles\";if(i>3)f=\"torso_bubbles\";playfxontag(level._effect[f],s,\"tag_origin\");s thread two_gone(3+randomfloat(3));}}\r\n"
    "two_gone(t){wait t;self delete();}\r\n"
    "two_lerp(n,o,t){two_raise();p=two_2();if(!isdefined(p))return;s=getent(n,\"targetname\");if(!isdefined(s))s=getstruct(n,\"targetname\");e=spawn(\"script_model\",s.origin+o);e.angles=s.angles;e setmodel(\"tag_origin\");if(t>1)p thread two_bub();p lerp_player_view_to_tag(e,\"tag_origin\",t,1,0,0,0,0);if(t<1)p unlink();}\r\n"
#ifdef WAWSS_TEST
    "two_say(){level waittill(\"player_broke_stealth\",p);while(1){iprintln(\"stealth broken\");wait 4;}}\r\n"
    "two_flags(){level thread two_say();while(1){if(getdvar(\"two_log\")!=\"\"){iprintln(\"open \"+flag(\"player_by_opening\")+\" crawl \"+flag(\"crawl_done\")+\" w2 \"+flag(\"planes_wave2_come\")+\" near \"+flag(\"wave2_plane1_approaches\")+\" boom \"+flag(\"bombers_passing\")+\" b \"+flag(\"give_player_bullets\")+\" t \"+gettime());a=get_players();for(i=0;i<a.size;i++)iprintln(\"gun \"+(i+1)+\" \"+a[i] getcurrentweapon()+\" has \"+a[i] hasweapon(\"mosin_rifle_scoped\"));}wait 2;}}\r\n"
    // two_kill 1 or 2: that player hits an enemy every 2 seconds, once the planes are there; 3: player 2 hits Amsel
    "two_kills(){n=0;while(1){wait 2;k=getdvarint(\"two_kill\");if(k==0||get_players().size<2)continue;if(!flag(\"bombers_passing\")&&level.start_point==\"event1b\")continue;p=get_players()[1];if(k==1)p=get_players()[0];a=getaispeciesarray(\"axis\",\"all\");if(a.size==0)continue;e=a[0];for(i=1;i<a.size;i++)if(distance(a[i].origin,p.origin)<distance(e.origin,p.origin))e=a[i];if(k==3){e=level.officer;if(!isdefined(e)||!isalive(e))continue;}if(k==4){e=level.e2sniper;if(!isdefined(e)||!isalive(e))continue;}n++;iprintln(\"hit \"+n+\" of \"+a.size);e dodamage(e.health+500,p.origin,p);}}\r\n"
    "two_test(){level thread two_flags();level thread two_kills();while(1){s=getdvar(\"two_go\");if(s!=\"\"){setdvar(\"two_go\",\"\");a=strtok(s,\",\");p=get_players();for(i=0;i<p.size;i++)p[i] setorigin((int(a[0]),int(a[1])+i*40,int(a[2])));}h=getdvar(\"two_hurt\");if(h!=\"\"){setdvar(\"two_hurt\",\"\");p=get_players();v=p[int(h)-1];for(i=0;i<200&&v.health>0&&!v two_dn();i++){e=v geteye();magicbullet(\"mp40\",e+(0,0,45),e);wait .05;}}if(getdvar(\"two_safe\")==\"1\"){p=get_players();for(i=0;i<p.size;i++)p[i] enableinvulnerability();}wait .1;}}\r\n"
    "two_off(n,o){s=getdvar(n);if(s==\"\")return o;a=strtok(s,\",\");return (int(a[0]),int(a[1]),int(a[2]));}\r\n"
#else
    "two_off(n,o){return o;}\r\n"
#endif
    "two_near(){a=get_players();p=a[0];for(i=1;i<a.size;i++)if(a[i].health>0&&!a[i] two_dn()&&(p two_dn()||distance2d(a[i].origin,self.origin)<distance2d(p.origin,self.origin)))p=a[i];return p;}\r\n"
    // Waking up: the dark over the picture and the tilt are for both already, this is what is left for player 2.
    "two_groggy(){self setstance(\"prone\");self shellshock(\"sniper_intro\",55);level waittill(\"gunner_fired\");self freezecontrols(true);wait 8;self freezecontrols(false);}\r\n"
    // Whoever takes the rifle from the edge of the fountain: the other one has theirs, too. Asked is who has one: player 2 has none
    // after waking up, but the game still names it as the one in their hands.
    "two_take(g){self endon(\"death\");self switchtoweapon(g);for(i=0;i<50&&self getcurrentweapon()!=g;i++){wait .2;self switchtoweapon(g);}}\r\n"
    "two_gun(){g=\"mosin_rifle_scoped\";a=get_players();n=0;for(i=0;i<a.size;i++)if(a[i] hasweapon(g))n++;if(n==0)return \"none\";for(i=0;i<a.size;i++){p=a[i];if(!p hasweapon(g))p giveweapon(g);p thread two_take(g);"
    "if(p!=level.player){p setweaponammoclip(g,0);p setweaponammostock(g,0);if(flag(\"give_player_bullets\")){p setweaponammostock(g,99);p thread maps\\sniper_event1::is_player_firing_during_boom();}}}return g;}\r\n";
constexpr Change kVendetta1[] = {
    {"wakeup_in_fountain", "level.ground_ref_ent = spawn( \"script_model\", (0,0,0) );", ";", "if(!isdefined(level.ground_ref_ent))level.ground_ref_ent=spawn(\"script_model\",(0,0,0));"},
    {"wakeup_in_fountain", "level.player playerSetGroundReferenceEnt( level.ground_ref_ent );", ";", "self playerSetGroundReferenceEnt(level.ground_ref_ent);"},
    {"wakeup_in_fountain", "self thread groggy_wakeup();", ";", "if(self==level.player)self thread groggy_wakeup();else self thread two_groggy();"},
    {"wakeup_in_fountain", "get_players()[0] FreezeControls( false );", ";", "self freezecontrols(false);"},
    {"wakeup_in_fountain", "spots = getstructarray(\"bombers_distance_start\", \"targetname\");", ";", "spots=[];if(self==level.player)spots=getstructarray(\"bombers_distance_start\",\"targetname\");"},
    {"wakeup_in_fountain", "thread spawn_fast_planes();", ";", "if(self==level.player)thread spawn_fast_planes();"},
    {"switch_rifles", "weap = level.player getcurrentweapon();", ";", "weap=two_gun();"},
};
constexpr Change kVendetta1b[] = {
    {"event1_shooting_start", "get_players()[0] takeallweapons();", ";", "while(get_players().size<2)wait .05;wait .5;a=get_players();for(i=0;i<a.size;i++)a[i] takeallweapons();"},
    {"crouch_hint", "while(get_players()[0] getstance() != \"crouch\" )", "\" )", "if(two_hint(\"crouch\",&\"SCRIPT_PLATFORM_SNIPER_HINT_CROUCH\"))"},
    {"e1_backtrack_blocking", "getent(\"into_event2\", \"targetname\") waittill (\"trigger\");", "trigger_on();", "getent(\"into_event2\", \"targetname\") waittill(\"trigger\",w);level thread two_wall(\"e1_backtrack_blocker\",w);"},
};
constexpr Change kVendetta2[] = {
    {"player_knocked_down2", "get_players()[0] allowstand(true);", "setstance(\"stand\");", "two_st(true,false,false,false,\"stand\");"},
    {"player_knocked_down2", "get_players()[0] allowstand(true);", "setstance(\"stand\");", "two_st(true,true,true,true,\"stand\");"},
    {"player_knocked_down2", "get_players()[0] stopshellshock( );", ";", "a=get_players();for(i=0;i<a.size;i++)a[i] stopshellshock();"},
    // The game starts this scene for every player: the beam fell twice at once, everybody was burnt twice and Reznov said each line twice. Once is enough, player 2 is seen to by two_beam.
    {"building_burn", "array_thread(players, ::player_knocked_down2);", ";", "players[0] thread player_knocked_down2();"},
    {"player_knocked_down2", "player Setclientdvar( \"bg_prone_yawcap\", \"85\" );", "= false;", "a=get_players();for(i=0;i<a.size;i++){a[i] setclientdvar(\"bg_prone_yawcap\",\"85\");a[i].nopronerotation=false;}"},
    {"player_bb_jumpout", "player lerp_player_view_to_position(", "(", "level thread two_jump();player lerp_player_view_to_position("},
    {"player_out_of_bb", "self shellshock( \"tankblast\", 5 );", ";", "level thread two_out();self shellshock(\"tankblast\",5);"},
    {"", "magicbullet (\"mosin_rifle_scoped_noflash\", spot1.origin, get_players()[0] geteye());", ";", "p=level.hero two_near();magicbullet(\"mosin_rifle_scoped_noflash\",spot1.origin,p geteye());"},
    {"", "level.player thread kill_on_hit(\"inside_sniper_building\", spot1.origin, spot1);", ";", "p thread kill_on_hit(\"inside_sniper_building\",spot1.origin,spot1);"},
    {"", "while(get_players()[0] getstance() != \"prone\" )", "\" )", "if(two_hint(\"prone\",&\"SNIPER_EASY_PRONE_DESC\"))"},
    {"building_burn", "level.player thread trig_burn_u(burntrigs[i]);", ";", "{a=get_players();for(j=0;j<a.size;j++)a[j] thread trig_burn_u(burntrigs[i]);}"},
    {"make_player_prone", "get_players()[0] setblur( 0.2,", ",", "self setblur(.2,"},
    {"make_player_prone", "get_players()[0] setblur( 0.2,", ",", "self setblur(.2,"},
    // the duel: he hunts whoever shot last, and shoots at whom he sees
    {"sniper_on_u", "player = get_players()[0];", ";", ""},
    {"sniper_on_u", "sniper_shoot(get_players()[0], undefined, node, num);", ";", "sniper_shoot(player,undefined,node,num);"},
    {"sniper_shoot", "if (shotspot != get_players()[0])", "])", "if(isplayer(shotspot))level.two_a=shotspot;if(!isplayer(shotspot))"},
    {"sniper_shoot", "shotspot = get_players()[0] geteye();", ";", "shotspot=level.two_a geteye();"},
    {"sniper_shoot", "shotspot = get_players()[0] geteye();", ";", "shotspot=level.two_a geteye();"},
    {"player_vs_sniper", "thread sniper_on_u_damage_control();", ";", "a=get_players();for(i=0;i<a.size;i++)a[i] thread sniper_on_u_damage_control();"},
    {"player_vs_sniper", "if ( player isfiring() || flag(\"player_shotat_sniper\") )", "\") )", "player=two_shot(player);if(player isfiring()||flag(\"player_shotat_sniper\"))"},
    {"sniper_on_u_damage_control", "player = get_players()[0];", ";", "player=self;self.two_h=0;self endon(\"death\");"},
    {"sniper_on_u_damage_control", "player waittill (\"damage\", amount, attacker);", ";", "player waittill(\"damage\",amount,attacker);if(player two_dn())continue;"},
    {"sniper_on_u_damage_control", "player dodamage(damage_amount * damage_modifier,", ";", "two_hit(player,damage_amount*damage_modifier);"},
    {"", "bullettracer(spot1.origin, get_players()[0].origin, true);", ";", "bullettracer(spot1.origin,players[i].origin,true);"},
    {"", "magicbullet (\"mosin_rifle_scoped_noflash\", spot1.origin, get_players()[0].origin);", ";", "magicbullet(\"mosin_rifle_scoped_noflash\",spot1.origin,players[i].origin);"},
    {"", "get_players()[0] dodamage (get_players()[0].health *10, spot1.origin);", ";", "players[i] dodamage(players[i].health*10,spot1.origin);"},
    {"mannequin_damage_control", "if (get_players()[0] != attacker)", "attacker)", "if(!isplayer(attacker))"},
    {"hero_downstairs_bb", "getent(\"sarge_over_table\", \"targetname\") waittill (\"trigger\");", "trigger_on();", "getent(\"sarge_over_table\", \"targetname\") waittill(\"trigger\",w);level thread two_wall(\"player_backup_bbstairs_blocker\",w);"},
    {"e2_backtrack_blocking", "getent(\"inside_sniper_building_trig\", \"script_noteworthy\") waittill (\"trigger\");", "trigger_on();", "getent(\"inside_sniper_building_trig\", \"script_noteworthy\") waittill(\"trigger\",w);level thread two_wall(\"sniper_building_playerclip\",w);"},
    {"", "level.player thread stealth_checker();", ";", "two_quiet();"},
    {"give_ammo_to_stupid_player", "while(level.difficulty < 3)", ")", "k=1;while(level.difficulty<3)"},
    {"give_ammo_to_stupid_player", "weap = level.player getcurrentweapon();", ";", "if(get_players().size<2)k=0;else k=1-k;p=get_players()[k];weap=p getcurrentweapon();if(weap==\"none\"){wait 1;continue;}"},
    {"give_ammo_to_stupid_player", "level.player \tgetammocount(weap)", ")", "p getammocount(weap)"},
    {"give_ammo_to_stupid_player", "level.player setweaponammostock(", "(", "p setweaponammostock("},
    {"", "magicbullet (\"mosin_rifle_scoped_noflash\", shotspot.origin, level.player geteye() );", ";", "magicbullet(\"mosin_rifle_scoped_noflash\",shotspot.origin,trig.two_tch geteye());"},
    {"", "level.player thread kill_on_hit(ender,", ",", "trig.two_tch thread kill_on_hit(ender,"},
    {"no_sniper_backtracking", "trig waittill(\"trigger\");", ";", "two_bring();while(!two_past(250))wait .1;trig waittill(\"trigger\",w);"},
    {"no_sniper_backtracking", "level.player geteye()", ")", "w geteye()"},
    {"no_sniper_backtracking", "level.player dodamage (level.player.health*10,", ",", "w dodamage(w.health*10,"},
};
constexpr Change kVendetta3[] = {
    {"event3_start", "level.player SetViewModel( \"viewmodel_rus_guardsinged_arms\" );", ";", "two_arms();"},
    {"", "level.player thread stealth_checker();", ";", "two_quiet();"},
    {"", "if (level.player isfiring() )", " )", "if(two_fire())"},
    {"", "trig thread waittill_trigg_and_say(\"more_infantry\", 1);", "trigger_on();", "trig thread waittill_trigg_and_say(\"more_infantry\",1);trig waittill(\"trigger\",w);level thread two_wall(\"e3_plank_blocker\",w);"},
    {"", "getent(\"player_inplace\", \"script_noteworthy\") waittill (\"trigger\");", "trigger_on();", "getent(\"player_inplace\", \"script_noteworthy\") waittill(\"trigger\",w);level thread two_wall(\"e3_ladderbacktrack_clip\",w);"},
};
constexpr Change kVendetta4[] = {
    {"", "getstructarray(\"event4_player_start\", \"targetname\");", ";", "two_at(getstructarray(\"event4_player_start\",\"targetname\"));"},
    {"event5_skipto", "getstructarray(\"event4_player_start\", \"targetname\");", ";", "two_at(getstructarray(\"event4_player_start\",\"targetname\"));"},
    {"", "get_players()[0] giveweapon(\"mosin_rifle_scoped\");", "SwitchToWeapon( \"mosin_rifle_scoped\" );", "two_arm();"},
    {"event5_skipto", "get_players()[0] giveweapon(\"mosin_rifle_scoped\");", "SwitchToWeapon( \"mosin_rifle_scoped\" );", "two_arm();"},
    {"sarge_cqb_control", "level.player thread player_fires();", ";", "array_thread(get_players(),::player_fires);"},
    // both wait for a shot: what follows it happens once
    {"player_fires", "flag_set(\"reznov_perch_speech1\");", ";", "if(isdefined(level.two_f))return;level.two_f=1;flag_set(\"reznov_perch_speech1\");"},
    {"player_fires", "players[0].ignoreme = false;", ";", "for(i=0;i<players.size;i++)players[i].ignoreme=false;"},
    {"levelend", "level.player unlink();", ";", "a=get_players();for(i=0;i<a.size;i++)a[i] unlink();"},
    {"levelend", "level.player shellshock(\"sniper_water\", 20);", ";", "two_shock(\"sniper_water\",20);"},
    {"killtrig_loop", "while(level.player.health > 0)", ")", "while(get_players()[0].health>0)"},
    {"event5_start", "level.player disableweapons();", ";", "two_w(false);two_bring();"},
    {"event5_start", "level.player lerp_player_view_to_tag(", "(", "level thread two_lerp(\"player_stunned_by_e5_tank\",two_off(\"two_ot\",(0,45,0)),.4);level.player lerp_player_view_to_tag("},
    {"event5_start", "level.player shellshock( \"tankblast\", 4 );", ";", "two_shock(\"tankblast\",4);"},
    {"event5_start", "level.player allowstand(false);", "setstance(\"prone\");", "two_st(false,false,true,false,\"prone\");"},
    {"event5_start", "level.player allowstand(true);", "allowjump(true);", "two_st(true,true,true,true,\"stand\");"},
    {"event5_start", "level.player enableweapons();", ";", "two_w(true);"},
    {"", "getent(\"hideweapon_trig\", \"targetname\") waittill (\"trigger\");", ";", "getent(\"hideweapon_trig\",\"targetname\") waittill(\"trigger\");two_w(false);"},
    {"", "level.player setcandamage(false);", ";", "a=get_players();for(i=0;i<a.size;i++)a[i] setcandamage(false);"},
    {"", "level.player lerp_player_view_to_tag( spot1, \"tag_origin\", 1.5,", "1.5,", "level thread two_lerp(\"riverfall_spot6\",two_off(\"two_or\",(0,45,0)),1.5);level.player lerp_player_view_to_tag(spot1,\"tag_origin\",1.5,"},
    {"limp_when_hit_hard", "level.player shellshock (\"tankblast\", 1);", ";", "two_shock(\"tankblast\",1);"},
    // the shots of Amsel's sniper hurt both alike
    {"officer_run", "level thread event4_damage_control();", ";", "a=get_players();for(i=0;i<a.size;i++)a[i] thread event4_damage_control();"},
    {"event4_damage_control", "player = get_players()[0];", ";", "player=self;self endon(\"death\");"},
    {"event4_damage_control", "player waittill (\"damage\", amount, attacker);", ";", "player waittill(\"damage\",amount,attacker);if(player two_dn())continue;"},
    {"event4_damage_control", "player dodamage(damage_amount * damage_modifier,", ";", "two_hit(player,damage_amount*damage_modifier);"},
};
constexpr Change kVendettaFoes[] = {  // those on the stairs hit both alike
    {"stairfloods_setup", "self own_player_hard();", ";", "a=get_players();for(i=0;i<a.size;i++){self.two_o=a[i];self thread own_player_hard();}"},
    {"own_player_hard", "while(1)", ")", "p=self.two_o;while(1)"},
    {"own_player_hard", "level.player waittill(\"damage\", amount, attacker);", ";", "p waittill(\"damage\",amount,attacker);if(p two_dn()||p.health<=40)continue;"},
    {"own_player_hard", "level.player dodamage(40,", ",", "p dodamage(40,"},
};
constexpr Change kVendettaAnim[] = {
    {"player_beam_anims", "level.player SetViewModel( \"viewmodel_rus_guardsinged_arms\" );", ";", "maps\\sniper::two_arms();level thread maps\\sniper::two_beam();"},
    {"player_beam_anims", "player_hands show();", ";", "player_hands show();player_hands maps\\sniper::two_unseen(maps\\sniper::two_2());"},
    {"shake_player_effect", "player = level.player;", ";", "if(isdefined(guy)&&isdefined(guy.two_h))return;player=level.player;level thread maps\\sniper::two_shake();"},
    // Amsel's sniper: at either player
    {"officers_sniper_shoot_atyou", "shotspot = get_players()[0] geteye();", ";", "a=get_players();p=a[randomint(a.size)];if(p maps\\sniper::two_dn())p=level.hero maps\\sniper::two_near();shotspot=p geteye();"},
    {"officers_sniper_shoot_atyou", "(get_players()[0] geteye())", "())", "(p geteye())"},
};
void script_one(char* text, const char* in, const char* from, const char* now) {  // everywhere in one function
  char place[80];
  snprintf(place, sizeof place, "\n%s(", in);
  char* a = strstr(text, place);
  for (char* p = a; a && (p = strstr(p, from)); p += strlen(now)) {
    char* const end = strstr(a + 1, "\n}");
    if (!end || p > end || !script_swap(p, from, from, 200, now)) break;
  }
}
char* vendetta(char* text) {
  if (!text || !match_for_two()) return text;
  const auto also = [](char* t) {  // who goes for player 1 goes for the nearer one
    script_all(t, "level.player istouching(", "two_touch("), script_all(t, "get_players()[0] istouching(", "two_touch(");
    script_all(t, "level.player PlayerSetGroundReferenceEnt( level.ground_ref_ent );", "two_ref();"), script_all(t, "level.player GetVelocity()", "two_v()");
    script_all(t, "get_players()[0] setblur( 2, 0.5 );", "two_blur(2,.5);"), script_all(t, "get_players()[0] setblur( 0, 0.5 );", "two_blur(0,.5);");
    for (const char* f : {"killtrig_loop", "stay_away_fromwall", "bad_player_bad", "fire_hurts_trigs"}) script_one(t, f, "level.player", "self.two_tch");
    script_one(t, "action_attack_checker", "level.player", "self");
    for (const char* f : {"sniper_on_u_damage_control", "event4_damage_control"}) script_one(t, f, "level.player_hits_sustained", "self.two_h");
    script_all(t, "axis[i] setgoalentity(get_players()[0]);", "axis[i] setgoalentity(axis[i] two_near());");
    const int n = script_all(t, "self setgoalentity(get_players()[0]);", "self setgoalentity(self two_near());") + script_all(t, "self setgoalentity(level.player);", "self setgoalentity(self two_near());") +
        script_all(t, "self set_goal_entity(get_players()[0]);", "self set_goal_entity(self two_near());") + script_all(t, "guys[i] setgoalentity(get_players()[0]);", "guys[i] setgoalentity(guys[i] two_near());");
    if (n) logf("Vendetta: %d go for the nearer player", n);
  };
  // After the mission before them they come as in the campaign for one: the game left out what is not marked as a mission for several.
  for (const char* m : {"add_level( \"sniper\",", "add_level( \"pby_fly\","})
    if (char* const a = strstr(text, m)) logf("%.20s comes in its place: %s", m + 11, script_swap(a, "false );", ";", 20, "true );") ? "ok" : "not as expected");
  if (strstr(text, "\nreznov_killed_streetguys()") && strstr(text, "maps\\sniper_event1::event1_start")) {
    if (char* const t = script_room(text, 0)) script_changes(t, "main", kVendetta), also(t), text = strcat(t, kVendettaMore);
  } else if (strstr(text, "\nwakeup_in_fountain()") && strstr(text, "\nswitch_rifles()")) {  // Heart of the Reich has the first one too, left over
    if (char* const t = script_room(text, 1)) script_changes(t, "event 1", kVendetta1), script_changes(t, "event 1 on", kVendetta1b), also(t), text = t;
  } else if (strstr(text, "\nplayer_knocked_down2()")) {
    if (char* const t = script_room(text, 2)) script_changes(t, "event 2", kVendetta2), also(t), text = t;
  } else if (strstr(text, "\ne3_sniping_cover_battle()")) {
    if (char* const t = script_room(text, 3)) script_changes(t, "event 3", kVendetta3), also(t), text = t;
  } else if (strstr(text, "\nevent5_skipto()")) {
    if (char* const t = script_room(text, 4)) script_changes(t, "event 4", kVendetta4), also(t), text = t;
  } else if (strstr(text, "\nplayer_beam_anims(guy)")) {
    if (char* const t = script_room(text, 5)) script_changes(t, "scenes", kVendettaAnim), text = t;
  } else if (strstr(text, "\nmy_name_is_daletski()")) {
    if (char* const t = script_room(text, 6)) script_changes(t, "enemies", kVendettaFoes), also(t), script_all(t, "level.player allowstand(true);", "two_st(true,true,true,true,\"stand\");"), text = t;
  } else if (strstr(text, "get_players()[0] dodamage(50, self.origin);") && strstr(text, "e1_where_u_goin")) {
    if (char* const t = script_room(text, 7)) script_all(t, "get_players()[0] dodamage(50, self.origin);", "p=self two_near();p dodamage(50,self.origin);"), script_all(t, "magicbullet (\"kar98k\", shotspot, get_players()[0].origin);", "p=self two_near();magicbullet(\"kar98k\",shotspot,p.origin);"), also(t), text = t;
  }
  if (strstr(text, "\nplayer_gets_weapons_back(player)") && strstr(text, "\nset_melee_timer(player)"))
    if (char* const t = script_room(text, 8)) script_changes(t, "dogs", kDogs), text = t;
  return text;
}

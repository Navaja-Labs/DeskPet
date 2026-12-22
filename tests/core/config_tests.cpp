#include "deskpet/config/config_manager.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
namespace { bool check(bool ok,const char* msg){if(!ok)std::cerr<<"FAIL: "<<msg<<'\n';return ok;} }
int main(){
 const auto dir=std::filesystem::temp_directory_path()/"deskpet-config-tests";std::error_code ec;std::filesystem::remove_all(dir,ec);
 deskpet::config::ConfigManager manager{dir/"nested"/"config.ini"};bool ok=true;auto d=manager.load();
 ok &= check(d.fps==24&&d.memory_profile==deskpet::config::MemoryProfile::Low,"performance defaults");
 ok &= check(d.gpu_mode==deskpet::config::GpuMode::Automatic&&d.gpu_acceleration,"automatic GPU default");
 ok &= check(d.appearance_frequency==deskpet::config::AppearanceFrequency::Normal&&d.visible_duration_seconds==10,"behavior defaults");
 ok &= check(d.screen_edge==deskpet::config::ScreenEdge::Any&&d.multi_monitor,"desktop defaults");
 ok &= check(d.hide_when_steam_game_running,"Steam game auto-hide default");
 auto s=d;s.gpu_mode=deskpet::config::GpuMode::Efficient;s.fps=60;s.notifications=true;s.language=deskpet::config::Language::English;
 s.appearance_frequency=deskpet::config::AppearanceFrequency::Frequent;s.movement_style=deskpet::config::MovementStyle::Active;s.visible_duration_seconds=30;
 s.idle_behavior=deskpet::config::IdleBehavior::Explore;s.cursor_interaction=false;s.multiple_pets=true;s.screen_edge=deskpet::config::ScreenEdge::Bottom;
 s.multi_monitor=false;s.always_on_top=false;s.hide_fullscreen=false;s.pause_when_locked=false;s.hide_when_steam_game_running=false;s.cpu_profile=deskpet::config::CpuProfile::Normal;s.background_animations=true;s.power_saver=true;
 std::string error;ok &= check(manager.save(s,&error),"save extended preferences");auto r=manager.load();
 ok &= check(r.gpu_mode==s.gpu_mode&&r.gpu_acceleration&&r.renderer==deskpet::config::Renderer::Gpu,"GPU mode round trip");
 ok &= check(r.appearance_frequency==s.appearance_frequency&&r.movement_style==s.movement_style&&r.visible_duration_seconds==30,"behavior round trip");
 ok &= check(r.idle_behavior==s.idle_behavior&&!r.cursor_interaction&&r.multiple_pets,"interaction round trip");
 ok &= check(r.screen_edge==s.screen_edge&&!r.multi_monitor&&!r.always_on_top&&!r.hide_fullscreen&&!r.pause_when_locked&&!r.hide_when_steam_game_running,"desktop and Steam behavior round trip");
 ok &= check(r.cpu_profile==s.cpu_profile&&r.background_animations&&r.power_saver,"performance round trip");
 {std::ofstream f(manager.file_path(),std::ios::trunc);f<<"fps=999\nvisible_duration_seconds=999\ngpu_acceleration=false\ngpu_mode=disabled\ngpu_memory_limit_mib=999\nrenderer=gpu\n";}
 auto bad=manager.load();ok &= check(bad.fps==24&&bad.visible_duration_seconds==10&&bad.renderer==deskpet::config::Renderer::Software&&bad.gpu_mode==deskpet::config::GpuMode::Disabled,"invalid values sanitized");
 {std::ofstream f(manager.file_path(),std::ios::trunc);f<<"gpu_acceleration=false\nrenderer=gpu\n";}
 auto legacy=manager.load();ok &= check(legacy.gpu_mode==deskpet::config::GpuMode::Disabled&&legacy.renderer==deskpet::config::Renderer::Software,"legacy disabled GPU preference migration");
 std::filesystem::remove_all(dir,ec);return ok?0:1;
}
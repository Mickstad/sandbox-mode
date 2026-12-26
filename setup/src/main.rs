#![cfg_attr(not(test), windows_subsystem = "windows")]
//! Sandbox Mode Setup: one window to put the plugin beside any ViceHook and pick the mods of each way of playing.
//! It uses no network. The two links open in the browser.
mod core;

use eframe::egui::{self, Color32, RichText};
use std::path::{Path, PathBuf};

const PINK: Color32 = Color32::from_rgb(214, 84, 140);
const DARK: Color32 = Color32::from_rgb(32, 32, 44);

struct App {
    french: bool,
    found: Vec<PathBuf>,
    at: usize,
    searched: bool,
    message: Option<(String, bool)>,
}

impl App {
    fn say(&self, fr: &'static str, en: &'static str) -> &'static str {
        if self.french { fr } else { en }
    }
    fn search(&mut self, dir: &Path) {
        self.found = core::find(dir);
        self.at = 0;
        self.searched = true;
        self.message = None;
    }
    fn report(&mut self, r: Result<Vec<String>, String>, fr: &'static str, en: &'static str) {
        self.message = Some(match r {
            Ok(left) if left.is_empty() => (self.say(fr, en).into(), true),
            Ok(left) => (format!("{}\n{}", self.say("Fait, sauf pour :", "Done, but for:"), left.join("\n")), false),
            Err(e) if e == "game" => (self.say("Ferme d'abord le jeu, puis recommence.", "Close the game first, then try again.").into(), false),
            Err(e) => (format!("{} {e}", self.say("Impossible :", "It didn't work:")), false),
        });
    }
}

fn open(target: &str) {
    let _ = std::process::Command::new("explorer.exe").arg(target).spawn();
}

/// Where players keep their launchers: beside this program, then the usual folders of the layers.
fn usual() -> Vec<PathBuf> {
    let mut v: Vec<PathBuf> = std::env::current_exe().ok().and_then(|p| p.parent().map(Path::to_path_buf)).into_iter().collect();
    if let Some(l) = std::env::var_os("LOCALAPPDATA").map(PathBuf::from) {
        v.extend(["larp", "vodka", "darner", "victory", "kelvaroq"].iter().map(|n| l.join(n)));
    }
    v
}

impl eframe::App for App {
    fn update(&mut self, ctx: &egui::Context, _: &mut eframe::Frame) {
        let dropped = ctx.input(|i| i.raw.dropped_files.first().and_then(|f| f.path.clone()));
        if let Some(p) = dropped {
            let dir = if p.is_dir() { p } else { p.parent().map(Path::to_path_buf).unwrap_or(p) };
            self.search(&dir);
        }
        egui::CentralPanel::default().frame(egui::Frame::new().fill(DARK).inner_margin(26.0)).show(ctx, |ui| {
            egui::ScrollArea::vertical().auto_shrink([false, false]).show(ui, |ui| {
                self.page(ui);
                ui.label(RichText::new(self.say("Sandbox Mode, par Mickstad. Mod gratuit et non officiel, sans lien avec Rockstar Games.", "Sandbox Mode, by Mickstad. A free, unofficial mod, not affiliated with Rockstar Games.")).size(12.5).weak());
            });
        });
    }
}

impl App {
    fn page(&mut self, ui: &mut egui::Ui) {
        ui.horizontal(|ui| {
            ui.label(RichText::new(self.say("Bac à sable", "Sandbox Mode")).size(32.0).strong().color(Color32::WHITE));
            ui.with_layout(egui::Layout::right_to_left(egui::Align::Center), |ui| {
                ui.selectable_value(&mut self.french, false, "EN");
                ui.selectable_value(&mut self.french, true, "FR");
            });
        });
        ui.label(self.say("Ajoute « BAC À SABLE » à l'écran d'accueil de GTA VI. Rien n'y est sauvegardé, et tes mods ne se chargent que là.",
                          "Adds \"SANDBOX\" to GTA VI's start screen. Nothing is saved there, and your mods load only there."));
        ui.add_space(14.0);

        self.card(ui, |app, ui| {
            ui.label(RichText::new(app.say("1. Ton launcher", "1. Your launcher")).size(18.0).strong());
            ui.label(app.say("Choisis son dossier, ou glisse-le ici : larp, VODKA, Tequila, larp-more-better, darner...", "Pick its folder, or drop it here: larp, VODKA, Tequila, larp-more-better, darner..."));
            ui.horizontal(|ui| {
                if ui.button(app.say("Choisir le dossier...", "Pick the folder...")).clicked() {
                    if let Some(d) = rfd::FileDialog::new().pick_folder() {
                        app.search(&d);
                    }
                }
            });
            for (i, m) in app.found.clone().iter().enumerate() {
                if ui.radio(app.at == i, m.display().to_string()).clicked() {
                    app.at = i;
                    app.message = None;
                }
            }
            if app.found.is_empty() && app.searched {
                ui.colored_label(Color32::from_rgb(255, 190, 90), app.say("Pas de ViceHook dans ce dossier. Le bac à sable en a besoin : installe-le d'abord, puis reviens ici.",
                                                                         "No ViceHook in this folder. The sandbox needs it: install it first, then come back."));
                if ui.button(app.say("Ouvrir la page de ViceHook", "Open ViceHook's page")).clicked() {
                    open("https://github.com/0x000NULL/vicehook/releases");
                }
            }
        });
        let Some(mods) = self.found.get(self.at).cloned() else { return };

        self.card(ui, |app, ui| {
            ui.label(RichText::new(app.say("2. Installer", "2. Install")).size(18.0).strong());
            let (on, fresh) = (core::installed(&mods), core::up_to_date(&mods));
            let moving = core::movable(&mods);
            if !moving.is_empty() {
                ui.label(format!("{} {}", app.say("Ces mods se chargent aussi dans l'histoire. Ils seront rangés pour que tu puisses choisir :", "These mods load in your story too. They will be moved, so you can choose:"), moving.join(", ")));
            }
            let stays = core::stays(&mods);
            if !stays.is_empty() {
                ui.label(format!("{} {}", app.say("Restent chargés dans les deux cas, car ils font partie de ViceHook :", "These stay loaded both ways, as they are part of ViceHook:"), stays.join(", ")));
            }
            ui.horizontal(|ui| {
                let label = if !on { app.say("Installer", "Install") } else if !fresh { app.say("Mettre à jour", "Update") } else { app.say("Ranger les mods", "Move the mods") };
                if (!fresh || !moving.is_empty()) && ui.add(egui::Button::new(RichText::new(label).color(Color32::WHITE).strong()).fill(PINK)).clicked() {
                    let r = core::install(&mods);
                    app.report(r, "C'est installé. Lance le jeu comme d'habitude, avec ton launcher.", "Installed. Start the game as always, with your launcher.");
                }
                if on && fresh && moving.is_empty() {
                    ui.colored_label(Color32::from_rgb(120, 220, 150), app.say("Installé et à jour", "Installed and up to date"));
                }
                if on && ui.button(app.say("Désinstaller", "Uninstall")).on_hover_text(app.say("Remet tes mods à leur place.", "Puts your mods back where they were.")).clicked() {
                    let r = core::uninstall(&mods);
                    app.report(r, "C'est désinstallé, et tes mods sont à leur place.", "Uninstalled, and your mods are back in place.");
                }
            });
            if let Some((t, good)) = &app.message {
                ui.colored_label(if *good { Color32::from_rgb(120, 220, 150) } else { Color32::from_rgb(255, 140, 120) }, t);
            }
        });

        if core::installed(&mods) {
            self.card(ui, |app, ui| {
                ui.label(RichText::new(app.say("3. Tes mods", "3. Your mods")).size(18.0).strong());
                let mut list = core::list(&mods);
                if list.is_empty() {
                    ui.label(app.say("Aucun mod pour l'instant. Mets tes fichiers .asi, avec leurs dossiers, dans le dossier des mods.", "No mod yet. Put your .asi files, with their folders, in the mods folder."));
                }
                let mut changed = false;
                egui::Grid::new("mods").num_columns(3).spacing([40.0, 8.0]).show(ui, |ui| {
                    if !list.is_empty() {
                        ui.label("");
                        ui.label(app.say("Bac à sable", "Sandbox"));
                        ui.label(app.say("Histoire", "Story"));
                        ui.end_row();
                    }
                    for m in &mut list {
                        ui.label(RichText::new(&m.file[..m.file.len() - 4]).color(Color32::WHITE));
                        changed |= ui.checkbox(&mut m.sandbox, "").changed();
                        changed |= ui.checkbox(&mut m.story, "").changed();
                        ui.end_row();
                    }
                });
                if changed {
                    if let Err(e) = core::save(&mods, &list) {
                        app.message = Some((e.to_string(), false));
                    }
                }
                if ui.button(app.say("Ouvrir le dossier des mods", "Open the mods folder")).clicked() {
                    open(&mods.join("SandboxMode").join("mods").display().to_string());
                }
            });
            ui.label(app_help(self.french));
        }
    }

    fn card(&mut self, ui: &mut egui::Ui, add: impl FnOnce(&mut Self, &mut egui::Ui)) {
        egui::Frame::new().fill(Color32::from_rgb(44, 44, 60)).corner_radius(12.0).inner_margin(18.0).show(ui, |ui| {
            ui.set_width(ui.available_width());
            ui.spacing_mut().item_spacing.y = 8.0;
            add(self, ui);
        });
        ui.add_space(12.0);
    }
}

fn app_help(french: bool) -> &'static str {
    if french {
        "Dans le jeu : Carré (X sur Xbox, ou la touche B) ouvre le bac à sable. Croix (A) ouvre ton histoire."
    } else {
        "In the game: Square (X on Xbox, or the B key) opens the sandbox. Cross (A) opens your story."
    }
}

fn look(ctx: &egui::Context) {
    let mut f = egui::FontDefinitions::default();
    let dir = std::env::var_os("WINDIR").map(PathBuf::from).unwrap_or_else(|| "C:\\Windows".into()).join("Fonts");
    if let Ok(b) = std::fs::read(dir.join("segoeui.ttf")) {
        f.font_data.insert("segoe".into(), std::sync::Arc::new(egui::FontData::from_owned(b)));
        f.families.get_mut(&egui::FontFamily::Proportional).unwrap().insert(0, "segoe".into());
    }
    ctx.set_fonts(f);
    ctx.set_theme(egui::Theme::Dark);
    ctx.style_mut(|s| {
        s.text_styles.insert(egui::TextStyle::Body, egui::FontId::proportional(15.5));
        s.text_styles.insert(egui::TextStyle::Button, egui::FontId::proportional(15.5));
        s.spacing.button_padding = egui::vec2(14.0, 7.0);
        s.visuals.selection.bg_fill = PINK;
        s.visuals.override_text_color = Some(Color32::from_rgb(222, 222, 232));
    });
}

fn main() -> eframe::Result<()> {
    let french = std::process::Command::new("reg")
        .args(["query", "HKCU\\Control Panel\\International", "/v", "LocaleName"])
        .creation_flags_hidden()
        .output()
        .is_ok_and(|o| String::from_utf8_lossy(&o.stdout).contains("fr-"));
    // SANDBOX_SETUP_LANG: en or fr, over what Windows says
    let french = std::env::var("SANDBOX_SETUP_LANG").map_or(french, |l| l == "fr");
    let mut app = App { french, found: Vec::new(), at: 0, searched: false, message: None };
    let asked = std::env::args_os().nth(1).map(PathBuf::from);
    for d in asked.clone().into_iter().chain(usual()) {
        app.found = core::find(&d);
        if !app.found.is_empty() {
            break;
        }
    }
    app.searched = asked.is_some();
    let viewport = egui::ViewportBuilder::default().with_title("Sandbox Mode").with_inner_size([820.0, 760.0]).with_min_inner_size([620.0, 480.0]);
    eframe::run_native("SandboxModeSetup", eframe::NativeOptions { viewport, centered: true, ..Default::default() }, Box::new(|cc| {
        look(&cc.egui_ctx);
        Ok(Box::new(app))
    }))
}

trait Hidden {
    fn creation_flags_hidden(&mut self) -> &mut Self;
}
impl Hidden for std::process::Command {
    fn creation_flags_hidden(&mut self) -> &mut Self {
        std::os::windows::process::CommandExt::creation_flags(self, 0x0800_0000)
    }
}

// translations_rc.cpp -- French translations for every string baked into
// MediaAccess.rc (menus + dialog controls).
//
// The English source text (exactly as it appears in MediaAccess.rc) doubles
// as the lookup key. LocalizeDialog() / LocalizeMenu() walk the live HMENU /
// HWND tree and swap each English string for the active-language string
// returned by T().
//
// Accelerator hygiene: a menu's "&" hotkey letter must be unique within
// that menu (Windows ignores duplicates). When adding or editing a
// translation, scan the surrounding entries in the same MENU block and
// pick an "&" letter that isn't already used. Mismatched accelerators
// (e.g. EN "&File" → FR "&Fichier", both using 'F') are fine because each
// language renders only its own bindings.
//
// Tab-width abbreviations: some entries here intentionally use shorter
// phrasings than translations_ui.cpp because the .rc dialog control they
// drive has fixed pixel width. RegisterRcTranslations() runs LAST in
// InitTranslations() (see translations.cpp) so these abbreviated forms
// override any longer duplicates registered earlier.

#include "translations.h"

void RegisterRcTranslations() {
    // ===================================================================
    // MENU: &File
    // ===================================================================
    AddTranslation("en", "&File", L"&File");
    AddTranslation("fr", "&File", L"&Fichier");

    AddTranslation("en", "&Open...\tCtrl+O", L"&Open...\tCtrl+O");
    AddTranslation("fr", "&Open...\tCtrl+O", L"&Ouvrir...\tCtrl+O");

    AddTranslation("en", "Add &Folder...\tCtrl+Shift+O", L"Add &Folder...\tCtrl+Shift+O");
    AddTranslation("fr", "Add &Folder...\tCtrl+Shift+O", L"Ajouter un &dossier...\tCtrl+Shift+O");

    AddTranslation("en", "&Playlist...\tCtrl+P", L"&Playlist...\tCtrl+P");
    AddTranslation("fr", "&Playlist...\tCtrl+P", L"&Liste de lecture...\tCtrl+P");

    AddTranslation("en", "Open &URL...\tCtrl+U", L"Open &URL...\tCtrl+U");
    AddTranslation("fr", "Open &URL...\tCtrl+U", L"Ouvrir une &URL...\tCtrl+U");

    AddTranslation("en", "Paste from clip&board\tCtrl+V", L"Paste from clip&board\tCtrl+V");
    AddTranslation("fr", "Paste from clip&board\tCtrl+V", L"Coller depuis le &presse-papiers\tCtrl+V");

    AddTranslation("en", "&YouTube...\tCtrl+Y", L"&YouTube...\tCtrl+Y");
    AddTranslation("fr", "&YouTube...\tCtrl+Y", L"&YouTube...\tCtrl+Y");

    AddTranslation("en", "&Radio...\tCtrl+R", L"&Radio...\tCtrl+R");
    AddTranslation("fr", "&Radio...\tCtrl+R", L"&Radio...\tCtrl+R");

    AddTranslation("en", "&Add Stream to Favorites...\tCtrl+D", L"&Add Stream to Favorites...\tCtrl+D");
    AddTranslation("fr", "&Add Stream to Favorites...\tCtrl+D", L"&Ajouter le flux aux favoris...\tCtrl+D");

    AddTranslation("en", "&Podcasts...\tCtrl+Shift+P", L"&Podcasts...\tCtrl+Shift+P");
    AddTranslation("fr", "&Podcasts...\tCtrl+Shift+P", L"&Podcasts...\tCtrl+Shift+P");

    AddTranslation("en", "Extract audio &CD...\tCtrl+Shift+X", L"Extract audio &CD...\tCtrl+Shift+X");
    AddTranslation("fr", "Extract audio &CD...\tCtrl+Shift+X", L"Extraire un &CD audio...\tCtrl+Shift+X");

    AddTranslation("en", "&Schedule...\tCtrl+S", L"&Schedule...\tCtrl+S");
    AddTranslation("fr", "&Schedule...\tCtrl+S", L"&Planificateur...\tCtrl+S");

    AddTranslation("en", "Song &History...\tCtrl+Shift+H", L"Song &History...\tCtrl+Shift+H");
    AddTranslation("fr", "Song &History...\tCtrl+Shift+H", L"&Historique des morceaux...\tCtrl+Shift+H");

    AddTranslation("en", "Recent &Files", L"Recent &Files");
    AddTranslation("fr", "Recent &Files", L"&Fichiers récents");

    AddTranslation("en", "(Empty)", L"(Empty)");
    AddTranslation("fr", "(Empty)", L"(Vide)");

    AddTranslation("en", "&Hide to Tray\tCtrl+H", L"&Hide to Tray\tCtrl+H");
    AddTranslation("fr", "&Hide to Tray\tCtrl+H", L"Réduire dans la &barre d'état\tCtrl+H");

    AddTranslation("en", "O&ptions...\tCtrl+,", L"O&ptions...\tCtrl+,");
    AddTranslation("fr", "O&ptions...\tCtrl+,", L"O&ptions...\tCtrl+,");

    AddTranslation("en", "E&xit\tAlt+F4", L"E&xit\tAlt+F4");
    AddTranslation("fr", "E&xit\tAlt+F4", L"&Quitter\tAlt+F4");

    // ===================================================================
    // MENU: &Playback
    // ===================================================================
    AddTranslation("en", "&Playback", L"&Playback");
    AddTranslation("fr", "&Playback", L"&Lecture");

    AddTranslation("en", "&Play\tX", L"&Play\tX");
    AddTranslation("fr", "&Play\tX", L"&Lire\tX");

    AddTranslation("en", "Pa&use\tC", L"Pa&use\tC");
    AddTranslation("fr", "Pa&use\tC", L"Pa&use\tC");

    AddTranslation("en", "Play/Pause\tSpace", L"Play/Pause\tSpace");
    AddTranslation("fr", "Play/Pause\tSpace", L"Lecture/Pause\tEspace");

    AddTranslation("en", "&Stop\tV", L"&Stop\tV");
    AddTranslation("fr", "&Stop\tV", L"&Arrêter\tV");

    AddTranslation("en", "P&revious\tZ", L"P&revious\tZ");
    AddTranslation("fr", "P&revious\tZ", L"P&récédent\tZ");

    AddTranslation("en", "&Next\tB", L"&Next\tB");
    AddTranslation("fr", "&Next\tB", L"&Suivant\tB");

    AddTranslation("en", "S&huffle\tH", L"S&huffle\tH");
    AddTranslation("fr", "S&huffle\tH", L"Lecture a&léatoire\tH");

    AddTranslation("en", "Cr&ossfade\tF", L"Cr&ossfade\tF");
    AddTranslation("fr", "Cr&ossfade\tF", L"&Fondu enchaîné\tF");

    AddTranslation("en", "R&epeat", L"R&epeat");
    AddTranslation("fr", "R&epeat", L"R&épéter");
    AddTranslation("en", "Repeat &off",   L"Repeat &off");
    AddTranslation("fr", "Repeat &off",   L"Répétition &désactivée");
    AddTranslation("en", "Repeat &track", L"Repeat &track");
    AddTranslation("fr", "Repeat &track", L"Répéter la &piste");
    AddTranslation("en", "Repeat &all",   L"Repeat &all");
    AddTranslation("fr", "Repeat &all",   L"&Tout répéter");

    AddTranslation("en", "Seek &Backward\tLeft", L"Seek &Backward\tLeft");
    AddTranslation("fr", "Seek &Backward\tLeft", L"&Reculer\tGauche");

    AddTranslation("en", "Seek &Forward\tRight", L"Seek &Forward\tRight");
    AddTranslation("fr", "Seek &Forward\tRight", L"A&vancer\tDroite");

    AddTranslation("en", "&Beginning\tHome", L"&Beginning\tHome");
    AddTranslation("fr", "&Beginning\tHome", L"&Début\tHome");

    AddTranslation("en", "&Jump to Time...\tJ", L"&Jump to Time...\tJ");
    AddTranslation("fr", "&Jump to Time...\tJ", L"&Aller à un instant...\tJ");

    AddTranslation("en", "Volume &Up\tUp", L"Volume &Up\tUp");
    AddTranslation("fr", "Volume &Up\tUp", L"&Augmenter le volume\tHaut");

    AddTranslation("en", "Volume &Down\tDown", L"Volume &Down\tDown");
    AddTranslation("fr", "Volume &Down\tDown", L"&Diminuer le volume\tBas");

    AddTranslation("en", "Speak &Elapsed\tCtrl+Shift+E", L"Speak &Elapsed\tCtrl+Shift+E");
    AddTranslation("fr", "Speak &Elapsed\tCtrl+Shift+E", L"Annoncer le temps &écoulé\tCtrl+Shift+E");

    AddTranslation("en", "Speak &Remaining\tCtrl+Shift+R", L"Speak &Remaining\tCtrl+Shift+R");
    AddTranslation("fr", "Speak &Remaining\tCtrl+Shift+R", L"Annoncer le temps &restant\tCtrl+Shift+R");

    AddTranslation("en", "Speak &Total\tCtrl+Shift+T", L"Speak &Total\tCtrl+Shift+T");
    AddTranslation("fr", "Speak &Total\tCtrl+Shift+T", L"Annoncer la durée &totale\tCtrl+Shift+T");

    // ===================================================================
    // MENU: &Video
    // ===================================================================
    AddTranslation("en", "&Video", L"&Video");
    AddTranslation("fr", "&Video", L"&Vidéo");

    AddTranslation("en", "&Fullscreen\tF11", L"&Fullscreen\tF11");
    AddTranslation("fr", "&Fullscreen\tF11", L"&Plein écran\tF11");

    AddTranslation("en", "Cycle &Subtitles", L"Cycle &Subtitles");
    AddTranslation("fr", "Cycle &Subtitles", L"Changer de &sous-titres");

    AddTranslation("en", "&Load Subtitle File...", L"&Load Subtitle File...");
    AddTranslation("fr", "&Load Subtitle File...", L"&Charger un fichier de sous-titres...");

    AddTranslation("en", "Subtitles &Off", L"Subtitles &Off");
    AddTranslation("fr", "Subtitles &Off", L"Désactiver les sous-titres (&O)");

    AddTranslation("en", "Cycle &Audio Track", L"Cycle &Audio Track");
    AddTranslation("fr", "Cycle &Audio Track", L"Changer de piste &audio");

    AddTranslation("en", "Cycle Aspect &Ratio", L"Cycle Aspect &Ratio");
    AddTranslation("fr", "Cycle Aspect &Ratio", L"Changer le format d'&image");

    AddTranslation("en", "Take Scr&eenshot", L"Take Scr&eenshot");
    AddTranslation("fr", "Take Scr&eenshot", L"Prendre une &capture d'écran");

    // ===================================================================
    // MENU: &Help
    // ===================================================================
    AddTranslation("en", "&Help", L"&Help");
    AddTranslation("fr", "&Help", L"&Aide");

    AddTranslation("en", "&Readme", L"&Readme");
    AddTranslation("fr", "&Readme", L"Lis&ez-moi");

    AddTranslation("en", "Check for &Updates...", L"Check for &Updates...");
    AddTranslation("fr", "Check for &Updates...", L"Rechercher des &mises à jour...");

    AddTranslation("en", "Download latest &version (manual install)...",
                   L"Download latest &version (manual install)...");
    AddTranslation("fr", "Download latest &version (manual install)...",
                   L"Télécharger la dernière &version (installation manuelle)...");

    AddTranslation("en", "&Audio formats...", L"&Audio formats...");
    AddTranslation("fr", "&Audio formats...", L"Formats &audio...");

    AddTranslation("en", "&Contact us...", L"&Contact us...");
    AddTranslation("fr", "&Contact us...", L"Nous &contacter...");

    AddTranslation("en", "Make a &donation...", L"Make a &donation...");
    AddTranslation("fr", "Make a &donation...", L"Faire un &don...");

    AddTranslation("en", "Contact us", L"Contact us");
    AddTranslation("fr", "Contact us", L"Nous contacter");

    AddTranslation("en", "Make a donation", L"Make a donation");
    AddTranslation("fr", "Make a donation", L"Faire un don");

    // v2.29 — Help -> About (menu label + MessageBox title/body labels). The
    // app name, "ReaperAccessible", the URL and the commit SHA are NOT localized.
    AddTranslation("en", "A&bout MediaAccess...", L"A&bout MediaAccess...");
    AddTranslation("fr", "A&bout MediaAccess...", L"À &propos de MediaAccess...");

    AddTranslation("en", "About MediaAccess", L"About MediaAccess");
    AddTranslation("fr", "About MediaAccess", L"À propos de MediaAccess");

    AddTranslation("en", "Version: ", L"Version: ");
    AddTranslation("fr", "Version: ", L"Version : ");

    AddTranslation("en", "Publisher: ", L"Publisher: ");
    AddTranslation("fr", "Publisher: ", L"Éditeur : ");

    AddTranslation("en", "Project page: ", L"Project page: ");
    AddTranslation("fr", "Project page: ", L"Page du projet : ");

    AddTranslation("en", "Could not open your email client. Please write to "
                         "reaperaccessible@gmail.com manually.",
                   L"Could not open your email client. Please write to "
                   L"reaperaccessible@gmail.com manually.");
    AddTranslation("fr", "Could not open your email client. Please write to "
                         "reaperaccessible@gmail.com manually.",
                   L"Impossible d'ouvrir votre logiciel de courriel. "
                   L"Veuillez écrire à reaperaccessible@gmail.com manuellement.");

    AddTranslation("en", "Could not open the donation page in your browser.",
                   L"Could not open the donation page in your browser.");
    AddTranslation("fr", "Could not open the donation page in your browser.",
                   L"Impossible d'ouvrir la page de don dans votre navigateur.");

    // v1.65 — Speech tab: position announcement after seek
    AddTranslation("en", "Announce &position after a seek",
                   L"Announce &position after a seek");
    AddTranslation("fr", "Announce &position after a seek",
                   L"Annoncer la &position après un déplacement");

    // v1.81 — Speech tab: speak subtitles (renamed in v1.82 hotfix)
    AddTranslation("en", "Speak &subtitles",
                   L"Speak &subtitles");
    AddTranslation("fr", "Speak &subtitles",
                   L"Énoncer les &sous-titres");

    // Speech tab: read subtitles with a prefetched Edge neural voice
    AddTranslation("en", "Read subtitles with a &neural voice (Edge, online)",
                   L"Read subtitles with a &neural voice (Edge, online)");
    AddTranslation("fr", "Read subtitles with a &neural voice (Edge, online)",
                   L"Lire les sous-titres avec une voix &neuronale (Edge, en ligne)");
    // v2.44 — mnemonics deconflicted on the Speech tab: voice uses Alt+C
    // (EN "voi&ce:" / FR Alt+X "Voi&x"), Preview uses Alt+W (EN "Previe&w" /
    // FR Alt+U "Aperç&u"), the duck label gets Alt+K (EN) / Alt+O (FR).
    AddTranslation("en", "Subtitle voi&ce:", L"Subtitle voi&ce:");
    AddTranslation("fr", "Subtitle voi&ce:", L"Voi&x des sous-titres :");
    AddTranslation("en", "&Language:", L"&Language:");
    AddTranslation("fr", "&Language:", L"&Langue :");
    AddTranslation("en", "Previe&w", L"Previe&w");
    AddTranslation("fr", "Previe&w", L"Aperç&u");
    AddTranslation("en", "Video volume while spea&king:", L"Video volume while spea&king:");
    AddTranslation("fr", "Video volume while spea&king:", L"V&olume de la vidéo pendant la voix :");
    AddTranslation("en", "Speech &rate:", L"Speech &rate:");
    AddTranslation("fr", "Speech &rate:", L"&Débit :");
    AddTranslation("en", "Normal", L"Normal");
    AddTranslation("fr", "Normal", L"Normal");
    // Ducking-combo parenthetical hints (v2.44).
    AddTranslation("en", "(off)", L"(off)");
    AddTranslation("fr", "(off)", L"(désactivé)");
    AddTranslation("en", "(mute)", L"(mute)");
    AddTranslation("fr", "(mute)", L"(muet)");
    AddTranslation("en", "All languages", L"All languages");
    AddTranslation("fr", "All languages", L"Toutes les langues");
    AddTranslation("en", "Preview failed", L"Preview failed");
    AddTranslation("fr", "Preview failed", L"Échec de l'aperçu");

    // v2.48 — Books tab: read books with an Edge neural voice. Reuses the
    // already-translated "&Language:", "Previe&w" and "Speech &rate:" labels.
    AddTranslation("en", "Read books with a neural voice (Ed&ge, online)",
                   L"Read books with a neural voice (Ed&ge, online)");
    AddTranslation("fr", "Read books with a neural voice (Ed&ge, online)",
                   L"Lire les livres avec une voix neuronale (Ed&ge, en ligne)");
    AddTranslation("en", "Book voi&ce:", L"Book voi&ce:");
    AddTranslation("fr", "Book voi&ce:", L"Voi&x des livres :");
    AddTranslation("en", "Preview &voice", L"Preview &voice");
    AddTranslation("fr", "Preview &voice", L"Aperçu de la &voix");
    // v2.44 — spoken when the active subtitle track is image-based (PGS/VobSub):
    // there is no text to synthesize, so explain the silence in the user's language.
    AddTranslation("en", "Image-based subtitles cannot be read aloud",
                   L"Image-based subtitles cannot be read aloud");
    AddTranslation("fr", "Image-based subtitles cannot be read aloud",
                   L"Les sous-titres en image ne peuvent pas être lus à voix haute");

    // v1.63 — Audio slots menu and dialog
    AddTranslation("en", "Audio &slots...", L"Audio &slots...");
    AddTranslation("fr", "Audio &slots...", L"&Slots audio...");
    AddTranslation("en", "Audio slots",     L"Audio slots");
    AddTranslation("fr", "Audio slots",     L"Slots audio");
    AddTranslation("en", "&Slot 1:",  L"&Slot 1 :");
    AddTranslation("fr", "&Slot 1:",  L"&Slot 1 :");
    AddTranslation("en", "S&lot 2:",  L"S&lot 2 :");
    AddTranslation("fr", "S&lot 2:",  L"S&lot 2 :");
    AddTranslation("en", "Sl&ot 3:",  L"Sl&ot 3 :");
    AddTranslation("fr", "Sl&ot 3:",  L"Sl&ot 3 :");
    AddTranslation("en", "Slo&t 4:",  L"Slo&t 4 :");
    AddTranslation("fr", "Slo&t 4:",  L"Slo&t 4 :");
    AddTranslation("en", "Slot &5:",  L"Slot &5 :");
    AddTranslation("fr", "Slot &5:",  L"Slot &5 :");
    AddTranslation("en", "Slot &6:",  L"Slot &6 :");
    AddTranslation("fr", "Slot &6:",  L"Slot &6 :");
    AddTranslation("en", "Slot &7:",  L"Slot &7 :");
    AddTranslation("fr", "Slot &7:",  L"Slot &7 :");
    AddTranslation("en", "Slot &8:",  L"Slot &8 :");
    AddTranslation("fr", "Slot &8:",  L"Slot &8 :");
    AddTranslation("en", "Slot &9:",  L"Slot &9 :");
    AddTranslation("fr", "Slot &9:",  L"Slot &9 :");
    AddTranslation("en", "Slot 1&0:", L"Slot 1&0 :");
    AddTranslation("fr", "Slot 1&0:", L"Slot 1&0 :");
    AddTranslation("en", "&Refresh device list", L"&Refresh device list");
    AddTranslation("fr", "&Refresh device list", L"&Actualiser la liste des périphériques");
    AddTranslation("en", "Assign keyboard shortcuts to slots from Tools > Actions.",
                   L"Assign keyboard shortcuts to slots from Tools > Actions.");
    AddTranslation("fr", "Assign keyboard shortcuts to slots from Tools > Actions.",
                   L"Assignez des raccourcis aux slots depuis Outils > Actions.");

    // v1.55 — sleep-timer menu cascade
    AddTranslation("en", "Sleep &timer", L"Sleep &timer");
    AddTranslation("fr", "Sleep &timer", L"Minuterie de &sommeil");
    AddTranslation("en", "&15 minutes", L"&15 minutes");
    AddTranslation("fr", "&15 minutes", L"&15 minutes");
    AddTranslation("en", "&30 minutes", L"&30 minutes");
    AddTranslation("fr", "&30 minutes", L"&30 minutes");
    AddTranslation("en", "&45 minutes", L"&45 minutes");
    AddTranslation("fr", "&45 minutes", L"&45 minutes");
    AddTranslation("en", "&1 hour",     L"&1 hour");
    AddTranslation("fr", "&1 hour",     L"&1 heure");
    AddTranslation("en", "1h &30",      L"1h &30");
    AddTranslation("fr", "1h &30",      L"1h &30");
    AddTranslation("en", "&2 hours",    L"&2 hours");
    AddTranslation("fr", "&2 hours",    L"&2 heures");
    AddTranslation("en", "&Custom...\tF8",            L"&Custom...\tF8");
    AddTranslation("fr", "&Custom...\tF8",            L"&Personnalisée...\tF8");
    AddTranslation("en", "C&ancel timer\tShift+F8",   L"C&ancel timer\tShift+F8");
    AddTranslation("fr", "C&ancel timer\tShift+F8",   L"&Annuler la minuterie\tMaj+F8");
    AddTranslation("en", "&Speak remaining\tCtrl+F8", L"&Speak remaining\tCtrl+F8");
    AddTranslation("fr", "&Speak remaining\tCtrl+F8", L"&Annoncer le temps restant\tCtrl+F8");

    AddTranslation("en", "A&nnounce track when MediaAccess gets focus",
                   L"A&nnounce track when MediaAccess gets focus");
    AddTranslation("fr", "A&nnounce track when MediaAccess gets focus",
                   L"A&nnoncer la piste quand MediaAccess reçoit le focus");

    // ===================================================================
    // DIALOG: IDD_OPTIONS - "Options"
    // ===================================================================
    AddTranslation("en", "Options", L"Options");
    AddTranslation("fr", "Options", L"Options");

    // Playback tab
    AddTranslation("en", "&Output device:", L"&Output device:");
    AddTranslation("fr", "&Output device:", L"Périphérique de &sortie :");

    AddTranslation("en", "&Allow volume above 100%", L"&Allow volume above 100%");
    AddTranslation("fr", "&Allow volume above 100%", L"&Autoriser le volume au-dessus de 100 %");

    AddTranslation("en", "&Remember playback state on exit", L"&Remember playback state on exit");
    AddTranslation("fr", "&Remember playback state on exit", L"Mémo&riser l'état de lecture à la fermeture");

    AddTranslation("en", "Remember p&osition if longer than:", L"Remember p&osition if longer than:");
    AddTranslation("fr", "Remember p&osition if longer than:", L"Mémoriser la p&osition si plus long que :");

    AddTranslation("en", "&Bring window to front when opening files", L"&Bring window to front when opening files");
    AddTranslation("fr", "&Bring window to front when opening files", L"&Mettre la fenêtre au premier plan à l'ouverture de fichiers");

    AddTranslation("en", "&Load all files in folder when opening single file", L"&Load all files in folder when opening single file");
    AddTranslation("fr", "&Load all files in folder when opening single file", L"&Charger tous les fichiers du dossier à l'ouverture d'un fichier");

    AddTranslation("en", "&Minimize to system tray", L"&Minimize to system tray");
    AddTranslation("fr", "&Minimize to system tray", L"Réduire dans la &barre d'état système");

    AddTranslation("en", "Show &track name in window title", L"Show &track name in window title");
    AddTranslation("fr", "Show &track name in window title", L"Afficher le nom de la pis&te dans le titre de la fenêtre");

    AddTranslation("en", "Auto-ad&vance to next playlist item", L"Auto-ad&vance to next playlist item");
    AddTranslation("fr", "Auto-ad&vance to next playlist item", L"Passer automati&quement à l'élément suivant");

    AddTranslation("en", "&Follow playback in playlist dialog", L"&Follow playback in playlist dialog");
    AddTranslation("fr", "&Follow playback in playlist dialog", L"&Suivre la lecture dans la liste de lecture");

    AddTranslation("en", "Check for &updates on startup", L"Check for &updates on startup");
    AddTranslation("fr", "Check for &updates on startup", L"Rechercher des mises à jo&ur au démarrage");

    AddTranslation("en", "Allow &multiple instances", L"Allow &multiple instances");
    AddTranslation("fr", "Allow &multiple instances", L"Autoriser les instances &multiples");

    AddTranslation("en", "Register all supported &file types", L"Register all supported &file types");
    AddTranslation("fr", "Register all supported &file types", L"Associer tous les types de &fichiers pris en charge");

    AddTranslation("en", "Automatically follow the default audio &device", L"Automatically follow the default audio &device");
    AddTranslation("fr", "Automatically follow the default audio &device", L"Suivre automatiquement le périphérique audio par &défaut");

    AddTranslation("en", "Re&wind on pause (ms):", L"Re&wind on pause (ms):");
    AddTranslation("fr", "Re&wind on pause (ms):", L"Re&culer à la pause (ms) :");

    AddTranslation("en", "Volu&me step:", L"Volu&me step:");
    AddTranslation("fr", "Volu&me step:", L"Pas de volu&me :");

    AddTranslation("en", "&History entries:", L"&History entries:");
    AddTranslation("fr", "&History entries:", L"&Historique (entrées) :");

    // Recording tab
    AddTranslation("en", "Record audio output to file. Press R to toggle recording.",
                   L"Record audio output to file. Press R to toggle recording.");
    AddTranslation("fr", "Record audio output to file. Press R to toggle recording.",
                   L"Enregistrer la sortie audio dans un fichier. Appuyez sur R pour activer l'enregistrement.");

    AddTranslation("en", "&Output folder:", L"&Output folder:");
    AddTranslation("fr", "&Output folder:", L"Dossier de s&ortie :");

    AddTranslation("en", "&Browse...", L"&Browse...");
    AddTranslation("fr", "&Browse...", L"&Parcourir...");

    AddTranslation("en", "Filename &template:", L"Filename &template:");
    AddTranslation("fr", "Filename &template:", L"&Modèle de nom de fichier :");

    AddTranslation("en", "(Uses strftime format: %Y=year, %m=month, %d=day, %H=hour, %M=min, %S=sec)",
                   L"(Available: {year}, {month}, {day}, {hour}, {minute}, {second})");
    AddTranslation("fr", "(Uses strftime format: %Y=year, %m=month, %d=day, %H=hour, %M=min, %S=sec)",
                   L"(Disponibles : {année}, {mois}, {jour}, {heure}, {minute}, {seconde})");

    AddTranslation("en", "&Format:", L"&Format:");
    AddTranslation("fr", "&Format:", L"&Format :");

    AddTranslation("en", "&Bitrate:", L"&Bitrate:");
    AddTranslation("fr", "&Bitrate:", L"&Débit :");

    // v1.94 — recording source + system device labels (Recording tab).
    AddTranslation("en", "Recording &source:", L"Recording &source:");
    AddTranslation("fr", "Recording &source:", L"&Source d'enregistrement :");
    AddTranslation("en", "System de&vice:", L"System de&vice:");
    AddTranslation("fr", "System de&vice:", L"Périphérique s&ystème :");

    AddTranslation("en", "(Bitrate only applies to MP3 and OGG formats)",
                   L"(Bitrate only applies to MP3 and OGG formats)");
    AddTranslation("fr", "(Bitrate only applies to MP3 and OGG formats)",
                   L"(Le débit ne s'applique qu'aux formats MP3 et OGG)");

    // YouTube tab — v1.71 download folder field + Browse button.
    // Mnemonic chosen as Alt+D in EN ("&Download") because Alt+W is already
    // owned by the Browse button (Bro&wse). In FR, Alt+C ("télé&chargement")
    // keeps Browse on Alt+R ("Pa&rcourir") — no conflict.
    AddTranslation("en", "&Download folder (empty = default):",
                   L"&Download folder (empty = default):");
    AddTranslation("fr", "&Download folder (empty = default):",
                   L"Dossier de télé&chargement (vide = par défaut) :");
    AddTranslation("en", "Bro&wse...",                              L"Bro&wse...");
    AddTranslation("fr", "Bro&wse...",                              L"Pa&rcourir...");

    // Downloads tab
    AddTranslation("en", "Configure podcast episode download settings.",
                   L"Configure podcast episode download settings.");
    AddTranslation("fr", "Configure podcast episode download settings.",
                   L"Configurer les paramètres de téléchargement des épisodes de podcast.");

    AddTranslation("en", "&Downloads folder:", L"&Downloads folder:");
    AddTranslation("fr", "&Downloads folder:", L"Dossier des &téléchargements :");

    AddTranslation("en", "&Organize downloads into folders by feed title",
                   L"&Organize downloads into folders by feed title");
    AddTranslation("fr", "&Organize downloads into folders by feed title",
                   L"&Organiser les téléchargements en dossiers par titre de flux");

    // Speech tab
    AddTranslation("en", "Configure speech feedback for various events.",
                   L"Configure speech feedback for various events.");
    AddTranslation("fr", "Configure speech feedback for various events.",
                   L"Configurer le retour vocal pour divers événements.");

    AddTranslation("en", "&Announce track changes", L"&Announce track changes");
    AddTranslation("fr", "&Announce track changes", L"&Annoncer les changements de piste");

    AddTranslation("en", "Speak &volume when adjusted", L"Speak &volume when adjusted");
    AddTranslation("fr", "Speak &volume when adjusted", L"Annoncer le &volume lors des ajustements");

    AddTranslation("en", "Speak &effect value when adjusted", L"Speak &effect value when adjusted");
    AddTranslation("fr", "Speak &effect value when adjusted", L"Annoncer la valeur d'&effet lors des ajustements");

    AddTranslation("en", "Announce YouTube effects activation", L"Announce YouTube effects activation");
    AddTranslation("fr", "Announce YouTube effects activation", L"Annoncer l'activation des effets YouTube");

    AddTranslation("en", "Clear cache when MediaAccess closes", L"Clear cache when MediaAccess closes");
    AddTranslation("fr", "Clear cache when MediaAccess closes", L"Vider le cache à la fermeture de MediaAccess");
    AddTranslation("en", "Subtitle &voice volume:", L"Subtitle &voice volume:");
    AddTranslation("fr", "Subtitle &voice volume:", L"Volume de la voix des sous-titres :");
    AddTranslation("en", "SoundFont status", L"SoundFont status");
    AddTranslation("fr", "SoundFont status", L"État de la SoundFont");
    AddTranslation("en", "&Test YouTube playback", L"&Test YouTube playback");
    AddTranslation("fr", "&Test YouTube playback", L"&Tester la lecture YouTube");
    AddTranslation("en", "S&pace plays/pauses in the playlist manager", L"S&pace plays/pauses in the playlist manager");
    AddTranslation("fr", "S&pace plays/pauses in the playlist manager", L"La barre d'es&pace lance/arrête la lecture dans le gestionnaire de listes");
    // DIALOG: IDD_PLAYLIST_RENAME (v2.69)
    AddTranslation("en", "Rename playlist", L"Rename playlist");
    AddTranslation("fr", "Rename playlist", L"Renommer la liste");
    AddTranslation("en", "New &name:", L"New &name:");
    AddTranslation("fr", "New &name:", L"Nouveau &nom :");
    AddTranslation("en", "Saved play&lists:", L"Saved play&lists:");
    AddTranslation("fr", "Saved play&lists:", L"Listes enre&gistrées :");
    AddTranslation("en", "De&lete playlist...", L"De&lete playlist...");
    AddTranslation("fr", "De&lete playlist...", L"Supprimer la l&iste...");
    AddTranslation("en", "Remove trac&k", L"Remove trac&k");
    AddTranslation("fr", "Remove trac&k", L"Retirer la pis&te");
    AddTranslation("en", "&Playlists folder (empty = default):", L"&Playlists folder (empty = default):");
    AddTranslation("fr", "&Playlists folder (empty = default):", L"Dossier des lis&tes de lecture (vide = par défaut) :");
    AddTranslation("en", "Brows&e...", L"Brows&e...");
    AddTranslation("fr", "Brows&e...", L"Parco&urir...");
    AddTranslation("en", "Select playlists folder", L"Select playlists folder");
    AddTranslation("fr", "Select playlists folder", L"Choisir le dossier des listes de lecture");
    // v2.74 — download-finished sounds (Options > Downloads)
    AddTranslation("en", "This sound file cannot be played; the built-in sound is used instead.", L"This sound file cannot be played; the built-in sound is used instead.");
    AddTranslation("fr", "This sound file cannot be played; the built-in sound is used instead.", L"Ce fichier son ne peut pas être lu ; le son intégré est utilisé à sa place.");
    AddTranslation("en", "Download settings (podcasts) and download sounds (podcasts and YouTube).", L"Download settings (podcasts) and download sounds (podcasts and YouTube).");
    AddTranslation("fr", "Download settings (podcasts) and download sounds (podcasts and YouTube).", L"Réglages des téléchargements (podcasts) et sons de fin de téléchargement (podcasts et YouTube).");
    AddTranslation("en", "Play a &sound when a download finishes", L"Play a &sound when a download finishes");
    AddTranslation("fr", "Play a &sound when a download finishes", L"Jouer un &son à la fin d'un téléchargement");
    AddTranslation("en", "Success sound", L"Success sound");
    AddTranslation("fr", "Success sound", L"Son de réussite");
    AddTranslation("en", "Success sound file:", L"Success sound file:");
    AddTranslation("fr", "Success sound file:", L"Fichier du son de réussite :");
    AddTranslation("en", "Browse for success sound...", L"Browse for success sound...");
    AddTranslation("fr", "Browse for success sound...", L"Parcourir pour le son de réussite...");
    AddTranslation("en", "Play success sound", L"Play success sound");
    AddTranslation("fr", "Play success sound", L"Écouter le son de réussite");
    AddTranslation("en", "Default success sound", L"Default success sound");
    AddTranslation("fr", "Default success sound", L"Son de réussite par défaut");
    AddTranslation("en", "Failure sound", L"Failure sound");
    AddTranslation("fr", "Failure sound", L"Son d'échec");
    AddTranslation("en", "Failure sound file:", L"Failure sound file:");
    AddTranslation("fr", "Failure sound file:", L"Fichier du son d'échec :");
    AddTranslation("en", "Browse for failure sound...", L"Browse for failure sound...");
    AddTranslation("fr", "Browse for failure sound...", L"Parcourir pour le son d'échec...");
    AddTranslation("en", "Play failure sound", L"Play failure sound");
    AddTranslation("fr", "Play failure sound", L"Écouter le son d'échec");
    AddTranslation("en", "Default failure sound", L"Default failure sound");
    AddTranslation("fr", "Default failure sound", L"Son d'échec par défaut");
    AddTranslation("en", "(built-in sound)", L"(built-in sound)");
    AddTranslation("fr", "(built-in sound)", L"(son intégré)");
    AddTranslation("en", "Select a sound file", L"Select a sound file");
    AddTranslation("fr", "Select a sound file", L"Choisir un fichier son");
    // v2.73 — "audio only" and the two YouTube subtitle boxes (voice / picture)
    AddTranslation("en", "Play YouTube as audio only, without the &picture", L"Play YouTube as audio only, without the &picture");
    AddTranslation("fr", "Play YouTube as audio only, without the &picture", L"Lire YouTube en audio seul, sans l'&image");
    AddTranslation("en", "From the YouTube window: starts faster, uses less data, and lets you use tempo, pitch and effects. Uncheck it to see the video picture.", L"From the YouTube window: starts faster, uses less data, and lets you use tempo, pitch and effects. Uncheck it to see the video picture.");
    AddTranslation("fr", "From the YouTube window: starts faster, uses less data, and lets you use tempo, pitch and effects. Uncheck it to see the video picture.", L"Depuis la fenêtre YouTube : démarre plus vite, consomme moins de données et permet le tempo, la hauteur et les effets. Décochez pour voir l'image de la vidéo.");
    AddTranslation("en", "Read YouTube &subtitles aloud", L"Read YouTube &subtitles aloud");
    AddTranslation("fr", "Read YouTube &subtitles aloud", L"Lire les &sous-titres YouTube à voix haute");
    AddTranslation("en", "Sh&ow YouTube subtitles on the picture", L"Sh&ow YouTube subtitles on the picture");
    AddTranslation("fr", "Sh&ow YouTube subtitles on the picture", L"A&fficher les sous-titres YouTube sur l'image");
    AddTranslation("en", "Preferred caption language:", L"Preferred caption language:");
    AddTranslation("fr", "Preferred caption language:", L"Langue de sous-titres préférée :");
    // v2.61 — YouTube autoplay next result (Options checkbox + spoken cues)
    AddTranslation("en", "Autoplay &next result when a video ends", L"Autoplay &next result when a video ends");
    AddTranslation("fr", "Autoplay &next result when a video ends", L"Lecture &automatique du résultat suivant à la fin d'une vidéo");
    // v2.71 — YouTube video quality (streaming)
    AddTranslation("en", "YouTube &video quality:", L"YouTube &video quality:");
    AddTranslation("fr", "YouTube &video quality:", L"Qualité &vidéo YouTube :");
    AddTranslation("en", "1080p maximum (recommended)", L"1080p maximum (recommended)");
    AddTranslation("fr", "1080p maximum (recommended)", L"1080p maximum (recommandé)");
    AddTranslation("en", "720p maximum", L"720p maximum");
    AddTranslation("fr", "720p maximum", L"720p maximum");
    AddTranslation("en", "480p maximum", L"480p maximum");
    AddTranslation("fr", "480p maximum", L"480p maximum");
    AddTranslation("en", "Best available", L"Best available");
    AddTranslation("fr", "Best available", L"La meilleure possible");
    AddTranslation("en", "Playing next: ", L"Playing next: ");
    AddTranslation("fr", "Playing next: ", L"Lecture du suivant : ");
    AddTranslation("en", "End of results", L"End of results");
    AddTranslation("fr", "End of results", L"Fin des résultats");
    AddTranslation("en", "Original", L"Original");
    AddTranslation("fr", "Original", L"Originale");
    AddTranslation("en", "English", L"English");      AddTranslation("fr", "English", L"Anglais");
    AddTranslation("en", "French", L"French");        AddTranslation("fr", "French", L"Français");
    AddTranslation("en", "Spanish", L"Spanish");      AddTranslation("fr", "Spanish", L"Espagnol");
    AddTranslation("en", "German", L"German");        AddTranslation("fr", "German", L"Allemand");
    AddTranslation("en", "Italian", L"Italian");      AddTranslation("fr", "Italian", L"Italien");
    AddTranslation("en", "Portuguese", L"Portuguese"); AddTranslation("fr", "Portuguese", L"Portugais");
    AddTranslation("en", "Dutch", L"Dutch");          AddTranslation("fr", "Dutch", L"Néerlandais");
    AddTranslation("en", "Japanese", L"Japanese");    AddTranslation("fr", "Japanese", L"Japonais");
    AddTranslation("en", "Korean", L"Korean");        AddTranslation("fr", "Korean", L"Coréen");
    AddTranslation("en", "Chinese", L"Chinese");      AddTranslation("fr", "Chinese", L"Chinois");

    AddTranslation("en", "Clear cache now...", L"Clear cache now...");
    AddTranslation("fr", "Clear cache now...", L"Vider le cache maintenant...");

    AddTranslation("en", "Limit cache size (MB, 0 = unlimited):", L"Limit cache size (MB, 0 = unlimited):");
    AddTranslation("fr", "Limit cache size (MB, 0 = unlimited):", L"Limite du cache (Mo, 0 = illimité) :");

    // Movement tab
    AddTranslation("en", "Seek amounts (use , and . to cycle):", L"Seek amounts (use , and . to cycle):");
    AddTranslation("fr", "Seek amounts (use , and . to cycle):",
                   L"Pas de recherche (utilisez , et . pour les faire défiler) :");

    AddTranslation("en", "&1 second", L"&1 second");
    AddTranslation("fr", "&1 second", L"&1 seconde");

    AddTranslation("en", "&5 seconds", L"&5 seconds");
    AddTranslation("fr", "&5 seconds", L"&5 secondes");

    AddTranslation("en", "1&0 seconds", L"1&0 seconds");
    AddTranslation("fr", "1&0 seconds", L"1&0 secondes");

    AddTranslation("en", "&30 seconds", L"&30 seconds");
    AddTranslation("fr", "&30 seconds", L"&30 secondes");

    AddTranslation("en", "1 &minute", L"1 &minute");
    AddTranslation("fr", "1 &minute", L"1 &minute");

    AddTranslation("en", "5 m&inutes", L"5 m&inutes");
    AddTranslation("fr", "5 m&inutes", L"5 m&inutes");

    AddTranslation("en", "10 min&utes", L"10 min&utes");
    AddTranslation("fr", "10 min&utes", L"10 min&utes");

    AddTranslation("en", "3&0 minutes", L"3&0 minutes");
    AddTranslation("fr", "3&0 minutes", L"3&0 minutes");

    AddTranslation("en", "1 &hour", L"1 &hour");
    AddTranslation("fr", "1 &hour", L"1 &heure");

    AddTranslation("en", "1 &track", L"1 &track");
    AddTranslation("fr", "1 &track", L"1 pis&te");

    AddTranslation("en", "5 t&racks", L"5 t&racks");
    AddTranslation("fr", "5 t&racks", L"5 pist&es");

    AddTranslation("en", "10 trac&ks", L"10 trac&ks");
    AddTranslation("fr", "10 trac&ks", L"10 pist&es");

    AddTranslation("en", "1 c&hapter (if available)", L"1 c&hapter (if available)");
    AddTranslation("fr", "1 c&hapter (if available)", L"1 c&hapitre (si disponible)");

    // v1.83 — Movement tab checkbox for the new subtitle cycle unit.
    AddTranslation("en", "1 &subtitle", L"1 &subtitle");
    AddTranslation("fr", "1 &subtitle", L"1 &sous-titre");

    AddTranslation("en", "&Add...", L"&Add...");
    AddTranslation("fr", "&Add...", L"&Ajouter...");

    AddTranslation("en", "&Edit...", L"&Edit...");
    AddTranslation("fr", "&Edit...", L"&Modifier...");

    AddTranslation("en", "&Remove", L"&Remove");
    AddTranslation("fr", "&Remove", L"&Retirer");

    // Effects tab
    AddTranslation("en", "Stream effects ([ ] to cycle, Up/Down to adjust):",
                   L"Stream effects ([ ] to cycle, Up/Down to adjust):");
    AddTranslation("fr", "Stream effects ([ ] to cycle, Up/Down to adjust):",
                   L"Effets de flux ([ ] pour les faire défiler, Haut/Bas pour ajuster) :");

    AddTranslation("en", "&Volume (0-400%)", L"&Volume (0-400%)");
    AddTranslation("fr", "&Volume (0-400%)", L"&Volume (0-400 %)");

    AddTranslation("en", "&Pitch (-12 to +12 semitones)", L"&Pitch (-12 to +12 semitones)");
    AddTranslation("fr", "&Pitch (-12 to +12 semitones)", L"&Hauteur (-12 à +12 demi-tons)");

    AddTranslation("en", "&Tempo (-50% to +100%)", L"&Tempo (-50% to +100%)");
    AddTranslation("fr", "&Tempo (-50% to +100%)", L"&Tempo (-50 % à +100 %)");

    AddTranslation("en", "Playback &Rate (0.5x - 2x)", L"Playback &Rate (0.5x - 2x)");
    AddTranslation("fr", "Playback &Rate (0.5x - 2x)", L"Vitesse de lectu&re (0,5x - 2x)");

    AddTranslation("en", "Step:", L"Step:");
    AddTranslation("fr", "Step:", L"Pas :");

    AddTranslation("en", "DSP effects (enable to add their parameters to cycle list):",
                   L"DSP effects (enable to add their parameters to cycle list):");
    AddTranslation("fr", "DSP effects (enable to add their parameters to cycle list):",
                   L"Effets DSP (activez pour ajouter leurs paramètres à la liste) :");

    AddTranslation("en", "Re&verb:", L"Re&verb:");
    AddTranslation("fr", "Re&verb:", L"Ré&verbération :");

    AddTranslation("en", "&Echo", L"&Echo");
    AddTranslation("fr", "&Echo", L"&Écho");

    AddTranslation("en", "E&Q (Bass/Mid/Treble)", L"E&Q (Bass/Mid/Treble)");
    AddTranslation("fr", "E&Q (Bass/Mid/Treble)", L"E&Q (Graves/Médiums/Aigus)");

    AddTranslation("en", "&Compressor", L"&Compressor");
    AddTranslation("fr", "&Compressor", L"&Compresseur");

    AddTranslation("en", "&Stereo Width (0-200%)", L"&Stereo Width (0-200%)");
    AddTranslation("fr", "&Stereo Width (0-200%)", L"Largeur &stéréo (0-200 %)");

    AddTranslation("en", "Ce&nter Cancel (-100 to +100%)", L"Ce&nter Cancel (-100 to +100%)");
    AddTranslation("fr", "Ce&nter Cancel (-100 to +100%)", L"Suppression du ce&ntre (-100 à +100 %)");

    AddTranslation("en", "&3D Audio (HRTF/Binaural)", L"&3D Audio (HRTF/Binaural)");
    AddTranslation("fr", "&3D Audio (HRTF/Binaural)", L"Audio &3D (HRTF/binaural)");

    AddTranslation("en", "Co&nvolution Reverb", L"Co&nvolution Reverb");
    AddTranslation("fr", "Co&nvolution Reverb", L"Réverbération conv.");

    AddTranslation("en", "IR File:", L"IR File:");
    AddTranslation("fr", "IR File:", L"Fichier IR :");

    AddTranslation("en", "...", L"...");
    AddTranslation("fr", "...", L"...");

    // Advanced tab
    AddTranslation("en", "Audio buffer settings (changes apply on next file load):",
                   L"Audio buffer settings (changes apply on next file load):");
    AddTranslation("fr", "Audio buffer settings (changes apply on next file load):",
                   L"Paramètres de tampon audio (s'applique au prochain chargement) :");

    AddTranslation("en", "&Buffer size:", L"&Buffer size:");
    AddTranslation("fr", "&Buffer size:", L"Taille de &tampon :");

    AddTranslation("en", "&Update period:", L"&Update period:");
    AddTranslation("fr", "&Update period:", L"Période de mise à jo&ur :");

    AddTranslation("en", "Lower values reduce latency but may cause audio glitches.",
                   L"Lower values reduce latency but may cause audio glitches.");
    AddTranslation("fr", "Lower values reduce latency but may cause audio glitches.",
                   L"Des valeurs faibles réduisent la latence mais peuvent causer des coupures.");

    AddTranslation("en", "Tempo/pitch &algorithm (changes apply on next file load):",
                   L"Tempo/pitch &algorithm (changes apply on next file load):");
    AddTranslation("fr", "Tempo/pitch &algorithm (changes apply on next file load):",
                   L"&Algorithme tempo/hauteur (s'applique au prochain chargement) :");

    AddTranslation("en", "EQ frequencies (Hz) - changes apply on next EQ enable:",
                   L"EQ frequencies (Hz) - changes apply on next EQ enable:");
    AddTranslation("fr", "EQ frequencies (Hz) - changes apply on next EQ enable:",
                   L"Fréquences EQ (Hz) - s'applique à la prochaine activation de l'EQ :");

    AddTranslation("en", "Bass (20-500):", L"Bass (20-500):");
    AddTranslation("fr", "Bass (20-500):", L"Graves (20-500) :");

    AddTranslation("en", "Mid (200-5k):", L"Mid (200-5k):");
    AddTranslation("fr", "Mid (200-5k):", L"Médiums (200-5k) :");

    AddTranslation("en", "Treble (2k-20k):", L"Treble (2k-20k):");
    AddTranslation("fr", "Treble (2k-20k):", L"Aigus (2k-20k) :");

    AddTranslation("en", "&Legacy volume (faster, but affects recordings)",
                   L"&Legacy volume (faster, but affects recordings)");
    AddTranslation("fr", "&Legacy volume (faster, but affects recordings)",
                   L"Vo&lume hérité (plus rapide, mais affecte les enregistrements)");

    AddTranslation("en", "Disable &batch delay (only catches one file at a time)",
                   L"Disable &batch delay (only catches one file at a time)");
    AddTranslation("fr", "Disable &batch delay (only catches one file at a time)",
                   L"Désactiver le délai de &lot (un seul fichier à la fois)");

    AddTranslation("en", "Reset station/podcast &order to alphabetical",
                   L"Reset station/podcast &order to alphabetical");
    AddTranslation("fr", "Reset station/podcast &order to alphabetical",
                   L"Réinitialiser l'&ordre des stations/podcasts (alphabétique)");

    // YouTube tab
    AddTranslation("en", "YouTube Data &API key (optional, enables search):",
                   L"YouTube Data &API key (optional, enables search):");
    AddTranslation("fr", "YouTube Data &API key (optional, enables search):",
                   L"Clé d'&API YouTube Data (facultatif, active la recherche) :");

    AddTranslation("en", "Get an API key from: console.cloud.google.com",
                   L"Get an API key from: console.cloud.google.com");
    AddTranslation("fr", "Get an API key from: console.cloud.google.com",
                   L"Obtenez une clé d'API sur : console.cloud.google.com");

    AddTranslation("en", "Without API key, yt-dlp will be used for search (slower).",
                   L"Without API key, yt-dlp will be used for search (slower).");
    AddTranslation("fr", "Without API key, yt-dlp will be used for search (slower).",
                   L"Sans clé d'API, yt-dlp sera utilisé pour la recherche (plus lent).");

    // SoundTouch tab
    AddTranslation("en", "SoundTouch settings (changes apply on next file load):",
                   L"SoundTouch settings (changes apply on next file load):");
    AddTranslation("fr", "SoundTouch settings (changes apply on next file load):",
                   L"Paramètres SoundTouch (s'applique au prochain chargement) :");

    AddTranslation("en", "&Anti-alias filter", L"&Anti-alias filter");
    AddTranslation("fr", "&Anti-alias filter", L"Filtre &anti-repliement");

    AddTranslation("en", "AA filter &length:", L"AA filter &length:");
    AddTranslation("fr", "AA filter &length:", L"&Longueur du filtre AA :");

    AddTranslation("en", "&Quick algorithm (lower quality, less CPU)",
                   L"&Quick algorithm (lower quality, less CPU)");
    AddTranslation("fr", "&Quick algorithm (lower quality, less CPU)",
                   L"Algorithme &rapide (qualité inférieure, moins de CPU)");

    AddTranslation("en", "&Prevent click (reduces artifacts)",
                   L"&Prevent click (reduces artifacts)");
    AddTranslation("fr", "&Prevent click (reduces artifacts)",
                   L"&Éviter les clics (réduit les artefacts)");

    AddTranslation("en", "&Interpolation:", L"&Interpolation:");
    AddTranslation("fr", "&Interpolation:", L"&Interpolation :");

    AddTranslation("en", "&Sequence (ms):", L"&Sequence (ms):");
    AddTranslation("fr", "&Sequence (ms):", L"&Séquence (ms) :");

    AddTranslation("en", "See&k window:", L"See&k window:");
    AddTranslation("fr", "See&k window:", L"F. recherche :");

    AddTranslation("en", "&Overlap:", L"&Overlap:");
    AddTranslation("fr", "&Overlap:", L"Recouvr. :");

    AddTranslation("en", "(0 = automatic for Sequence/Seek window)",
                   L"(0 = automatic for Sequence/Seek window)");
    AddTranslation("fr", "(0 = automatic for Sequence/Seek window)",
                   L"(0 = automatique pour Séquence/Fenêtre de recherche)");

    // Speedy tab
    AddTranslation("en", "Google Speedy algorithm settings:", L"Google Speedy algorithm settings:");
    AddTranslation("fr", "Google Speedy algorithm settings:",
                   L"Paramètres de l'algorithme Google Speedy :");

    AddTranslation("en", "Speedy uses nonlinear speedup optimized for speech.",
                   L"Speedy uses nonlinear speedup optimized for speech.");
    AddTranslation("fr", "Speedy uses nonlinear speedup optimized for speech.",
                   L"Speedy utilise une accélération non linéaire optimisée pour la parole.");

    AddTranslation("en", "It compresses vowels more than consonants for clarity.",
                   L"It compresses vowels more than consonants for clarity.");
    AddTranslation("fr", "It compresses vowels more than consonants for clarity.",
                   L"Il compresse les voyelles plus que les consonnes pour plus de clarté.");

    AddTranslation("en", "&Enable nonlinear speedup (recommended for speech)",
                   L"&Enable nonlinear speedup (recommended for speech)");
    AddTranslation("fr", "&Enable nonlinear speedup (recommended for speech)",
                   L"Activ&er l'accélération non linéaire (recommandée pour la parole)");

    // Signalsmith tab
    AddTranslation("en", "Signalsmith Stretch settings (changes apply on next file load):",
                   L"Signalsmith Stretch settings (changes apply on next file load):");
    AddTranslation("fr", "Signalsmith Stretch settings (changes apply on next file load):",
                   L"Paramètres Signalsmith Stretch (s'applique au prochain chargement) :");

    AddTranslation("en", "&Quality preset:", L"&Quality preset:");
    AddTranslation("fr", "&Quality preset:", L"Préréglage de &qualité :");

    AddTranslation("en", "&Tonality limit (Hz, 0 = auto):", L"&Tonality limit (Hz, 0 = auto):");
    AddTranslation("fr", "&Tonality limit (Hz, 0 = auto):", L"Limite de &tonalité (Hz, 0 = auto) :");

    AddTranslation("en", "Higher tonality limits preserve more harmonics during pitch shift.",
                   L"Higher tonality limits preserve more harmonics during pitch shift.");
    AddTranslation("fr", "Higher tonality limits preserve more harmonics during pitch shift.",
                   L"Une limite plus élevée préserve plus d'harmoniques lors du décalage de hauteur.");

    AddTranslation("en", "Use 0 for automatic, or 4000-8000 for speech, 8000-16000 for music.",
                   L"Use 0 for automatic, or 4000-8000 for speech, 8000-16000 for music.");
    AddTranslation("fr", "Use 0 for automatic, or 4000-8000 for speech, 8000-16000 for music.",
                   L"Utilisez 0 pour automatique, 4000-8000 pour la parole, 8000-16000 pour la musique.");

    // MIDI tab
    // Options > Crossfade tab
    AddTranslation("en", "Fade the end of a song into the next one, in a playlist or a folder of audio files:",
                   L"Fade the end of a song into the next one, in a playlist or a folder of audio files:");
    AddTranslation("fr", "Fade the end of a song into the next one, in a playlist or a folder of audio files:",
                   L"Fondre la fin d'une chanson dans la suivante, dans une liste de lecture ou un dossier de fichiers audio :");
    AddTranslation("en", "&Crossfade between songs", L"&Crossfade between songs");
    AddTranslation("fr", "&Crossfade between songs", L"&Fondu enchaîné entre les chansons");
    AddTranslation("en", "Crossfade &duration:", L"Crossfade &duration:");
    AddTranslation("fr", "Crossfade &duration:", L"&Durée du fondu enchaîné :");
    AddTranslation("en", "Crossfade &shape:", L"Crossfade &shape:");
    AddTranslation("fr", "Crossfade &shape:", L"F&orme du fondu enchaîné :");
    AddTranslation("en", "%d second", L"%d second");
    AddTranslation("fr", "%d second", L"%d seconde");
    AddTranslation("en", "%d seconds", L"%d seconds");
    AddTranslation("fr", "%d seconds", L"%d secondes");
    AddTranslation("en", "Smooth (constant level)", L"Smooth (constant level)");
    AddTranslation("fr", "Smooth (constant level)", L"Douce (niveau constant)");
    AddTranslation("en", "Linear", L"Linear");
    AddTranslation("fr", "Linear", L"Linéaire");
    AddTranslation("en", "S&kip the silence between songs", L"S&kip the silence between songs");
    AddTranslation("fr", "S&kip the silence between songs", L"Sauter le &silence entre les chansons");
    AddTranslation("en", "Silence &threshold:", L"Silence &threshold:");
    AddTranslation("fr", "Silence &threshold:", L"Seuil du sile&nce :");
    AddTranslation("en", "No crossfade between the tracks of the same &album",
                   L"No crossfade between the tracks of the same &album");
    AddTranslation("fr", "No crossfade between the tracks of the same &album",
                   L"Pas de fondu enchaîné entre les pistes d'un même &album");
    AddTranslation("en", "Even out the &volume:", L"Even out the &volume:");
    AddTranslation("fr", "Even out the &volume:", L"Égaliser le &volume :");
    AddTranslation("en", "&Preamplification:", L"&Preamplification:");
    AddTranslation("fr", "&Preamplification:", L"&Préamplification :");
    AddTranslation("en", "No", L"No");
    AddTranslation("fr", "No", L"Non");
    AddTranslation("en", "Track gain", L"Track gain");
    AddTranslation("fr", "Track gain", L"Gain de la piste");
    AddTranslation("en", "Album gain", L"Album gain");
    AddTranslation("fr", "Album gain", L"Gain de l'album");
    AddTranslation("en", "&Gesture crossfade (pause, stop, next or previous track):",
                   L"&Gesture crossfade (pause, stop, next or previous track):");
    AddTranslation("fr", "&Gesture crossfade (pause, stop, next or previous track):",
                   L"Fondu enchaîné des &gestes (pause, arrêt, piste suivante ou précédente) :");
    AddTranslation("en", "None (sharp cut)", L"None (sharp cut)");
    AddTranslation("fr", "None (sharp cut)", L"Aucun (coupure sèche)");

    AddTranslation("en", "MIDI playback settings (BASSMIDI):", L"MIDI playback settings (BASSMIDI):");
    AddTranslation("fr", "MIDI playback settings (BASSMIDI):",
                   L"Paramètres de lecture MIDI (BASSMIDI) :");

    // ASCII hyphen (see Formats note above): the .rc em dash compiled to mojibake
    // so this label was never translated to French and read garbled. Key must be
    // byte-identical to the now-ASCII .rc text.
    AddTranslation("en", "&SoundFont (.sf2/.sf3) - leave empty to use bundled FluidR3_GM:",
                   L"&SoundFont (.sf2/.sf3) - leave empty to use bundled FluidR3_GM:");
    AddTranslation("fr", "&SoundFont (.sf2/.sf3) - leave empty to use bundled FluidR3_GM:",
                   L"&SoundFont (.sf2/.sf3) - laisser vide pour utiliser FluidR3_GM inclus :");

    AddTranslation("en", "Using bundled FluidR3_GM (Frank Wen, MIT license).",
                   L"Using bundled FluidR3_GM (Frank Wen, MIT license).");
    AddTranslation("fr", "Using bundled FluidR3_GM (Frank Wen, MIT license).",
                   L"Utilisation de FluidR3_GM inclus (Frank Wen, licence MIT).");

    AddTranslation("en", "Using BASSMIDI built-in synth (basic sound).",
                   L"Using BASSMIDI built-in synth (basic sound).");
    AddTranslation("fr", "Using BASSMIDI built-in synth (basic sound).",
                   L"Utilisation du synthétiseur intégré BASSMIDI (son basique).");

    AddTranslation("en", "Ma&x voices (polyphony):", L"Ma&x voices (polyphony):");
    AddTranslation("fr", "Ma&x voices (polyphony):", L"Nb ma&x de voix (polyphonie) :");

    AddTranslation("en", "(1-1000, default 128)", L"(1-1000, default 128)");
    AddTranslation("fr", "(1-1000, default 128)", L"(1-1000, par défaut 128)");

    AddTranslation("en", "Use s&inc interpolation (higher quality, more CPU)",
                   L"Use s&inc interpolation (higher quality, more CPU)");
    AddTranslation("fr", "Use s&inc interpolation (higher quality, more CPU)",
                   L"Utiliser l'&interpolation sinc (qualité supérieure, plus de CPU)");

    // OK / Cancel
    AddTranslation("en", "OK", L"OK");
    AddTranslation("fr", "OK", L"OK");
    AddTranslation("en", "Cancel", L"Cancel");
    AddTranslation("fr", "Cancel", L"Annuler");
    AddTranslation("en", "Close", L"Close");
    AddTranslation("fr", "Close", L"Fermer");

    // ===================================================================
    // DIALOG: IDD_SCHED_ADD - "Add Scheduled Event"
    // ===================================================================
    AddTranslation("en", "&Action:", L"&Action:");
    AddTranslation("fr", "&Action:", L"&Action :");

    // ===================================================================
    // DIALOG: IDD_URL - "Open URL"
    // ===================================================================
    AddTranslation("en", "Open URL", L"Open URL");
    AddTranslation("fr", "Open URL", L"Ouvrir une URL");

    AddTranslation("en", "Enter stream &URL (http/https):", L"Enter stream &URL (http/https):");
    AddTranslation("fr", "Enter stream &URL (http/https):", L"Entrez l'&URL du flux (http/https) :");

    // ===================================================================
    // DIALOG: IDD_JUMPTOTIME - "Jump to Time"
    // ===================================================================
    AddTranslation("en", "Jump to Time", L"Jump to Time");
    AddTranslation("fr", "Jump to Time", L"Aller à un instant");

    AddTranslation("en", "Enter &time (mm:ss or hh:mm:ss):", L"Enter &time (mm:ss or hh:mm:ss):");
    AddTranslation("fr", "Enter &time (mm:ss or hh:mm:ss):",
                   L"Entrez l'&heure (mm:ss ou hh:mm:ss) :");

    // ===================================================================
    // DIALOG: IDD_PRESET_NAME - "Save Effect Preset"
    // ===================================================================
    AddTranslation("en", "Save Effect Preset", L"Save Effect Preset");
    AddTranslation("fr", "Save Effect Preset", L"Enregistrer un préréglage d'effet");

    AddTranslation("en", "Preset &name:", L"Preset &name:");
    AddTranslation("fr", "Preset &name:", L"&Nom du préréglage :");

    // ===================================================================
    // DIALOG: IDD_YOUTUBE - "YouTube"
    // ===================================================================
    AddTranslation("en", "YouTube", L"YouTube");
    AddTranslation("fr", "YouTube", L"YouTube");

    AddTranslation("en", "&Search or paste URL:", L"&Search or paste URL:");
    AddTranslation("fr", "&Search or paste URL:", L"&Rechercher ou coller une URL :");

    AddTranslation("en", "&Results:", L"&Results:");
    // m3 (v2.02): FR mnemonic moved off Alt+R. Both "&Rechercher ou coller une
    // URL :" and "&Résultats :" sat on Alt+R, so the key cycled between the two
    // controls instead of jumping. Reassign Results to Alt+A ("Résult&ats"),
    // which is free in IDD_YOUTUBE (other FR mnemonics: R=Rechercher, C=Charger,
    // T=Télécharger, O=options). English is unaffected (S/R/L/D/O — no clash).
    AddTranslation("fr", "&Results:", L"Résult&ats :");

    AddTranslation("en", "&Load More", L"&Load More");
    AddTranslation("fr", "&Load More", L"&Charger plus");

    // v1.95 — "Download with options..." button + IDD_YT_FORMATS picker
    AddTranslation("en", "Download with &options...", L"Download with &options...");
    AddTranslation("fr", "Download with &options...", L"Télécharger avec &options...");

    AddTranslation("en", "Choose format", L"Choose format");
    AddTranslation("fr", "Choose format", L"Choisir un format");

    AddTranslation("en", "Choose a &format to download:", L"Choose a &format to download:");
    AddTranslation("fr", "Choose a &format to download:",
                   L"Choisissez un &format à télécharger :");

    // v2.05 — dynamic dialog title (carries the format count so a screen reader
    // announces the full context before landing on the first row). %d is
    // substituted printf-free by FormatCount(), never by printf.
    AddTranslation("en", "Choose a format to download — %d formats",
                   L"Choose a format to download — %d formats");
    AddTranslation("fr", "Choose a format to download — %d formats",
                   L"Choisir un format à télécharger — %d formats");

    // v2.12 — YouTube window: new search label + "Download all" button.
    AddTranslation("en", "&Search or paste a video, playlist, or channel URL:",
                   L"&Search or paste a video, playlist, or channel URL:");
    AddTranslation("fr", "&Search or paste a video, playlist, or channel URL:",
                   L"&Rechercher ou coller une URL de vidéo, de liste de lecture ou de chaîne :");
    AddTranslation("en", "Download &all", L"Download &all");
    AddTranslation("fr", "Download &all", L"Tout téléc&harger");

    // v2.10 — the format-list label (the SysListView32's accessible name, read by
    // NVDA every time focus enters the list). Teaches the Space-to-tick
    // capability reliably, unlike the one-shot dialog caption. Must match the
    // exact LTEXT text in MediaAccess.rc so LocalizeDialog can swap it.
    // ASCII hyphen on purpose: the .rc is compiled by rc.exe with no UTF-8 code
    // page, so a non-ASCII em dash in the LTEXT comes out as mojibake at runtime
    // and the lookup key below would never match (label stays untranslated). The
    // key MUST be byte-identical to the compiled control text — keep it ASCII.
    AddTranslation("en", "F&ormats - Space to tick one or more, Enter to download:",
                   L"F&ormats - Space to tick one or more, Enter to download:");
    AddTranslation("fr", "F&ormats - Space to tick one or more, Enter to download:",
                   L"F&ormats - Espace pour cocher un ou plusieurs, Entrée pour télécharger :");

    // v2.10 — spoken when the user ticks more than one video track in the picker.
    AddTranslation("en", "Select at most one video track. You can add several audio tracks.",
                   L"Select at most one video track. You can add several audio tracks.");
    AddTranslation("fr", "Select at most one video track. You can add several audio tracks.",
                   L"Sélectionnez au plus une piste vidéo. Vous pouvez ajouter plusieurs pistes audio.");

    // SysListView32 accessible name + column headers (looked up via T()).
    AddTranslation("en", "Formats", L"Formats");
    AddTranslation("fr", "Formats", L"Formats");

    AddTranslation("en", "Format ID", L"Format ID");
    AddTranslation("fr", "Format ID", L"ID de format");

    AddTranslation("en", "Extension", L"Extension");
    AddTranslation("fr", "Extension", L"Extension");

    AddTranslation("en", "Resolution", L"Resolution");
    AddTranslation("fr", "Resolution", L"Résolution");

    AddTranslation("en", "Video codec", L"Video codec");
    AddTranslation("fr", "Video codec", L"Codec vidéo");

    AddTranslation("en", "Audio codec", L"Audio codec");
    AddTranslation("fr", "Audio codec", L"Codec audio");

    AddTranslation("en", "Size", L"Size");
    AddTranslation("fr", "Size", L"Taille");

    AddTranslation("en", "Note", L"Note");
    AddTranslation("fr", "Note", L"Note");

    // G (v2.00) — format-row resolution labels built in ParseFormatsArray. Were
    // hard-coded English; now localized to match the translated column headers.
    AddTranslation("en", "audio only", L"audio only");
    AddTranslation("fr", "audio only", L"audio seul");

    AddTranslation("en", "(video only)", L"(video only)");
    AddTranslation("fr", "(video only)", L"(vidéo seule)");

    // m4 (v2.02): codec cell label for an absent track. Replaces the em dash "—"
    // (silent at non-verbose NVDA punctuation levels → cell read as empty) in the
    // Video codec / Audio codec columns of the format picker.
    AddTranslation("en", "none", L"none");
    AddTranslation("fr", "none", L"aucun");

    // "Download" (no mnemonic) — OK button of the format picker.
    AddTranslation("en", "Download", L"Download");
    AddTranslation("fr", "Download", L"Télécharger");

    // ===================================================================
    // DIALOG: IDD_BOOKMARKS - "Bookmarks"
    // ===================================================================
    AddTranslation("en", "Bookmarks", L"Bookmarks");
    AddTranslation("fr", "Bookmarks", L"Signets");

    AddTranslation("en", "&Show:", L"&Show:");
    AddTranslation("fr", "&Show:", L"&Afficher :");

    AddTranslation("en", "Enter = jump, F2 = rename, Delete = remove, Escape = close",
                   L"Enter = jump, F2 = rename, Delete = remove, Escape = close");
    AddTranslation("fr", "Enter = jump, F2 = rename, Delete = remove, Escape = close",
                   L"Entrée = aller, F2 = renommer, Suppr = supprimer, Échap = fermer");

    // DIALOG: IDD_BOOKMARK_NAME (v2.80) — add (Shift+M) or rename (F2) a bookmark
    AddTranslation("en", "Bookmark &name:", L"Bookmark &name:");
    AddTranslation("fr", "Bookmark &name:", L"&Nom du signet :");
    AddTranslation("en", "Rename bookmark", L"Rename bookmark");
    AddTranslation("fr", "Rename bookmark", L"Renommer le signet");
    // Context menus (v2.80): bookmarks manager and main window
    AddTranslation("en", "Go to bookmark", L"Go to bookmark");
    AddTranslation("fr", "Go to bookmark", L"Aller au signet");
    AddTranslation("en", "Rename", L"Rename");
    AddTranslation("fr", "Rename", L"Renommer");
    AddTranslation("en", "Delete", L"Delete");
    AddTranslation("fr", "Delete", L"Supprimer");
    AddTranslation("en", "Enter", L"Enter");
    AddTranslation("fr", "Enter", L"Entrée");
    AddTranslation("en", "Del", L"Del");
    AddTranslation("fr", "Del", L"Suppr");
    AddTranslation("en", "Add named bookmark", L"Add named bookmark");
    AddTranslation("fr", "Add named bookmark", L"Ajouter un signet nommé");

    // ===================================================================
    // DIALOG: IDD_SONG_HISTORY - "Song History"
    // ===================================================================
    AddTranslation("en", "Song History", L"Song History");
    AddTranslation("fr", "Song History", L"Historique des morceaux");

    AddTranslation("en", "Recently played (Enter to play, Ctrl+C to copy):",
                   L"Recently played (Enter to play, Ctrl+C to copy):");
    AddTranslation("fr", "Recently played (Enter to play, Ctrl+C to copy):",
                   L"Lecture récente (Entrée pour lire, Ctrl+C pour copier) :");

    AddTranslation("en", "&Copy", L"&Copy");
    AddTranslation("fr", "&Copy", L"&Copier");

    AddTranslation("en", "C&lear", L"C&lear");
    AddTranslation("fr", "C&lear", L"Effa&cer");

    // ===================================================================
    // DIALOG: IDD_CD_RIP - "Extract audio CD" (v2.78)
    // ===================================================================
    AddTranslation("en", "Extract audio CD", L"Extract audio CD");
    AddTranslation("fr", "Extract audio CD", L"Extraire un CD audio");
    AddTranslation("en", "&Drive:", L"&Drive:");
    AddTranslation("fr", "&Drive:", L"&Lecteur :");
    AddTranslation("en", "&Tracks:", L"&Tracks:");
    AddTranslation("fr", "&Tracks:", L"&Pistes :");
    AddTranslation("en", "&Eject", L"&Eject");
    AddTranslation("fr", "&Eject", L"É&jecter");
    AddTranslation("en", "&Status:", L"&Status:");
    AddTranslation("fr", "&Status:", L"É&tat :");
    // "&Format:", "&Output folder:", "Bro&wse..." and "&Genre:" reuse the existing translations.
    AddTranslation("en", "Al&bum:", L"Al&bum:");
    AddTranslation("fr", "Al&bum:", L"Al&bum :");
    AddTranslation("en", "Album a&rtist:", L"Album a&rtist:");
    AddTranslation("fr", "Album a&rtist:", L"Artiste d&e l'album :");
    AddTranslation("en", "&Year:", L"&Year:");
    AddTranslation("fr", "&Year:", L"A&nnée :");
    AddTranslation("en", "Dis&c:", L"Dis&c:");
    AddTranslation("fr", "Dis&c:", L"Dis&que :");
    AddTranslation("en", "of", L"of");
    AddTranslation("fr", "of", L"sur");
    AddTranslation("en", "Co&mpilation (various artists)", L"Co&mpilation (various artists)");
    AddTranslation("fr", "Co&mpilation (various artists)", L"Co&mpilation (artistes variés)");
    AddTranslation("en", "Track tit&le:", L"Track tit&le:");
    AddTranslation("fr", "Track tit&le:", L"Titre de la pi&ste :");
    AddTranslation("en", "Track art&ist:", L"Track art&ist:");
    AddTranslation("fr", "Track art&ist:", L"Art&iste de la piste :");
    AddTranslation("en", "Q&uality:", L"Q&uality:");
    AddTranslation("fr", "Q&uality:", L"Q&ualité :");
    AddTranslation("en", "Options...", L"Options...");
    AddTranslation("fr", "Options...", L"Options...");
    AddTranslation("en", "Editio&ns...", L"Editio&ns...");
    AddTranslation("fr", "Editio&ns...", L"É&ditions...");

    // DIALOG: IDD_CD_RIP_OPTIONS - "Extraction options" (v2.78)
    AddTranslation("en", "Extraction options", L"Extraction options");
    AddTranslation("fr", "Extraction options", L"Options d'extraction");
    AddTranslation("en", "&Folder name:", L"&Folder name:");
    AddTranslation("fr", "&Folder name:", L"Nom du &dossier :");
    AddTranslation("en", "File &name:", L"File &name:");
    AddTranslation("fr", "File &name:", L"Nom du &fichier :");
    AddTranslation("en", "Names you can use:", L"Names you can use:");
    AddTranslation("fr", "Names you can use:", L"Noms utilisables :");
    AddTranslation("en", "&Preview:", L"&Preview:");
    AddTranslation("fr", "&Preview:", L"&Aperçu :");
    AddTranslation("en", "&Embed the cover in the files", L"&Embed the cover in the files");
    AddTranslation("fr", "&Embed the cover in the files", L"&Intégrer la pochette aux fichiers");
    AddTranslation("en", "Save the cover as f&older.jpg", L"Save the cover as f&older.jpg");
    AddTranslation("fr", "Save the cover as f&older.jpg", L"Enregistrer la pochette en f&older.jpg");
    AddTranslation("en", "Write a &CUE sheet", L"Write a &CUE sheet");
    AddTranslation("fr", "Write a &CUE sheet", L"Écrire un fichier &CUE");
    AddTranslation("en", "Write an &M3U8 playlist", L"Write an &M3U8 playlist");
    AddTranslation("fr", "Write an &M3U8 playlist", L"Écrire une liste de lecture &M3U8");
    AddTranslation("en", "Eject the disc &when done", L"Eject the disc &when done");
    AddTranslation("fr", "Eject the disc &when done", L"É&jecter le disque à la fin");
    AddTranslation("en", "E&xtraction mode:", L"E&xtraction mode:");
    AddTranslation("fr", "E&xtraction mode:", L"Mode d'e&xtraction :");
    AddTranslation("en", "Drive &read offset (samples, empty: automatic):", L"Drive &read offset (samples, empty: automatic):");
    AddTranslation("fr", "Drive &read offset (samples, empty: automatic):", L"Décalage de lectu&re du lecteur (échantillons, vide : automatique) :");
    AddTranslation("en", "De&tect...", L"De&tect...");
    AddTranslation("fr", "De&tect...", L"Dé&tecter...");
    AddTranslation("en", "&Verify with AccurateRip", L"&Verify with AccurateRip");
    AddTranslation("fr", "&Verify with AccurateRip", L"&Vérifier avec AccurateRip");
    AddTranslation("en", "Write a &log", L"Write a &log");
    AddTranslation("fr", "Write a &log", L"Écrire un journa&l");
    AddTranslation("en", "Write the volume &gain into the files (ReplayGain)", L"Write the volume &gain into the files (ReplayGain)");
    AddTranslation("fr", "Write the volume &gain into the files (ReplayGain)", L"Écrire le &gain du volume dans les fichiers (ReplayGain)");
    AddTranslation("en", "&Defaults", L"&Defaults");
    AddTranslation("fr", "&Defaults", L"Valeurs &par défaut");

    // DIALOG: IDD_CD_RELEASE - "Editions of this disc" (v2.78)
    AddTranslation("en", "Editions of this disc", L"Editions of this disc");
    AddTranslation("fr", "Editions of this disc", L"Éditions de ce disque");
    AddTranslation("en", "&Editions:", L"&Editions:");
    AddTranslation("fr", "&Editions:", L"&Éditions :");
    AddTranslation("en", "Open on &MusicBrainz", L"Open on &MusicBrainz");
    AddTranslation("fr", "Open on &MusicBrainz", L"Ouvrir sur &MusicBrainz");
    AddTranslation("en", "Search &again", L"Search &again");
    AddTranslation("fr", "Search &again", L"Chercher de &nouveau");
    AddTranslation("en", "&Submit this disc to MusicBrainz", L"&Submit this disc to MusicBrainz");
    AddTranslation("fr", "&Submit this disc to MusicBrainz", L"&Soumettre ce disque à MusicBrainz");
    AddTranslation("en", "E&xtract", L"E&xtract");
    AddTranslation("fr", "E&xtract", L"E&xtraire");
    AddTranslation("en", "Sto&p", L"Sto&p");
    AddTranslation("fr", "Sto&p", L"&Arrêter");

    // ===================================================================
    // DIALOG: IDD_RADIO - "Internet Radio"
    // ===================================================================
    AddTranslation("en", "Internet Radio", L"Internet Radio");
    AddTranslation("fr", "Internet Radio", L"Radio Internet");

    AddTranslation("en", "Enter = play, Delete = remove, Escape = close",
                   L"Enter = play, Delete = remove, Escape = close");
    AddTranslation("fr", "Enter = play, Delete = remove, Escape = close",
                   L"Entrée = lire, Suppr = retirer, Échap = fermer");

    AddTranslation("en", "&Import...", L"&Import...");
    AddTranslation("fr", "&Import...", L"&Importer...");

    AddTranslation("en", "&Export...", L"&Export...");
    AddTranslation("fr", "&Export...", L"&Exporter...");

    AddTranslation("en", "&Source:", L"&Source:");
    AddTranslation("fr", "&Source:", L"&Source :");

    AddTranslation("en", "&Search", L"&Search");
    AddTranslation("fr", "&Search", L"&Rechercher");

    AddTranslation("en", "Co&untry:", L"Co&untry:");
    AddTranslation("fr", "Co&untry:", L"&Pays :");

    AddTranslation("en", "S&tations:", L"S&tations:");
    AddTranslation("fr", "S&tations:", L"S&tations :");

    AddTranslation("en", "Enter = play, Escape = close", L"Enter = play, Escape = close");
    AddTranslation("fr", "Enter = play, Escape = close", L"Entrée = lire, Échap = fermer");

    AddTranslation("en", "Add to &Favorites", L"Add to &Favorites");
    AddTranslation("fr", "Add to &Favorites", L"Ajouter aux &favoris");

    // ===================================================================
    // DIALOG: IDD_RADIO_ADD - "Add Radio Station"
    // ===================================================================
    AddTranslation("en", "Add Radio Station", L"Add Radio Station");
    AddTranslation("fr", "Add Radio Station", L"Ajouter une station radio");

    AddTranslation("en", "Station &name:", L"Station &name:");
    AddTranslation("fr", "Station &name:", L"&Nom de la station :");

    AddTranslation("en", "Stream &URL:", L"Stream &URL:");
    AddTranslation("fr", "Stream &URL:", L"&URL du flux :");

    AddTranslation("en", "(e.g., http://stream.example.com:8000/radio.mp3)",
                   L"(e.g., http://stream.example.com:8000/radio.mp3)");
    AddTranslation("fr", "(e.g., http://stream.example.com:8000/radio.mp3)",
                   L"(ex. http://stream.example.com:8000/radio.mp3)");

    // Edit Station (set dynamically in code)
    AddTranslation("en", "Edit Station", L"Edit Station");
    AddTranslation("fr", "Edit Station", L"Modifier la station");

    // ===================================================================
    // DIALOG: IDD_SCHEDULER - "Scheduler"
    // ===================================================================
    AddTranslation("en", "Scheduler", L"Scheduler");
    AddTranslation("fr", "Scheduler", L"Planificateur");

    AddTranslation("en", "Scheduled events (Enter = toggle, Delete = remove, Escape = close):",
                   L"Scheduled events (Enter = toggle, Delete = remove, Escape = close):");
    AddTranslation("fr", "Scheduled events (Enter = toggle, Delete = remove, Escape = close):",
                   L"Événements planifiés (Entrée = activer/désactiver, Suppr = retirer, Échap = fermer) :");

    // ===================================================================
    // DIALOG: IDD_SCHED_ADD - "Add Scheduled Event"
    // ===================================================================
    AddTranslation("en", "Add Scheduled Event", L"Add Scheduled Event");
    AddTranslation("fr", "Add Scheduled Event", L"Ajouter un événement planifié");

    AddTranslation("en", "Edit Scheduled Event", L"Edit Scheduled Event");
    AddTranslation("fr", "Edit Scheduled Event", L"Modifier l'événement planifié");

    AddTranslation("en", "&Name:", L"&Name:");
    AddTranslation("fr", "&Name:", L"&Nom :");

    AddTranslation("en", "&File:", L"&File:");
    AddTranslation("fr", "&File:", L"&Fichier :");

    AddTranslation("en", "Ra&dio:", L"Ra&dio:");
    AddTranslation("fr", "Ra&dio:", L"Ra&dio :");

    AddTranslation("en", "&Date:", L"&Date:");
    AddTranslation("fr", "&Date:", L"&Date :");

    // YouTube search filter dropdowns (label + items). D&uration:/&Date:/S&ort:/
    // (None) are already translated above / in translations_player.cpp.
    AddTranslation("en", "&Features:", L"&Features:");
    AddTranslation("fr", "&Features:", L"&Fonctionnalités :");
    AddTranslation("en", "(All)", L"(All)");
    AddTranslation("fr", "(All)", L"(Tout)");
    AddTranslation("en", "Under 4 minutes", L"Under 4 minutes");
    AddTranslation("fr", "Under 4 minutes", L"Moins de 4 minutes");
    AddTranslation("en", "4 to 20 minutes", L"4 to 20 minutes");
    AddTranslation("fr", "4 to 20 minutes", L"4 à 20 minutes");
    AddTranslation("en", "Over 20 minutes", L"Over 20 minutes");
    AddTranslation("fr", "Over 20 minutes", L"Plus de 20 minutes");
    AddTranslation("en", "(Any time)", L"(Any time)");
    AddTranslation("fr", "(Any time)", L"(Tout)");
    AddTranslation("en", "Last hour", L"Last hour");
    AddTranslation("fr", "Last hour", L"Dernière heure");
    AddTranslation("en", "Today", L"Today");
    AddTranslation("fr", "Today", L"Aujourd'hui");
    AddTranslation("en", "This week", L"This week");
    AddTranslation("fr", "This week", L"Cette semaine");
    AddTranslation("en", "This month", L"This month");
    AddTranslation("fr", "This month", L"Ce mois-ci");
    AddTranslation("en", "This year", L"This year");
    AddTranslation("fr", "This year", L"Cette année");
    AddTranslation("en", "Relevance", L"Relevance");
    AddTranslation("fr", "Relevance", L"Pertinence");
    AddTranslation("en", "Upload date", L"Upload date");
    AddTranslation("fr", "Upload date", L"Date de mise en ligne");
    AddTranslation("en", "View count", L"View count");
    AddTranslation("fr", "View count", L"Nombre de vues");
    // v2.62 — Sort combo labels state the (only) direction YouTube search supports.
    AddTranslation("en", "Upload date (newest first)", L"Upload date (newest first)");
    AddTranslation("fr", "Upload date (newest first)", L"Date de mise en ligne (du plus récent au plus ancien)");
    AddTranslation("en", "View count (most viewed first)", L"View count (most viewed first)");
    AddTranslation("fr", "View count (most viewed first)", L"Nombre de vues (du plus vu au moins vu)");
    AddTranslation("en", "Live", L"Live");
    AddTranslation("fr", "Live", L"En direct");
    AddTranslation("en", "4K", L"4K");
    AddTranslation("fr", "4K", L"4K");
    AddTranslation("en", "HD", L"HD");
    AddTranslation("fr", "HD", L"HD");
    AddTranslation("en", "Subtitles/CC", L"Subtitles/CC");
    AddTranslation("fr", "Subtitles/CC", L"Sous-titres");
    AddTranslation("en", "Creative Commons", L"Creative Commons");
    AddTranslation("fr", "Creative Commons", L"Creative Commons");

    // v2.61 (Phase 1) — Type filter dropdown + enriched result announcements.
    // "Video" and "Playlist" are already translated elsewhere (identical values);
    // only the new keys are added here.
    AddTranslation("en", "T&ype:", L"T&ype:");
    AddTranslation("fr", "T&ype:", L"T&ype :");
    AddTranslation("en", "Channel", L"Channel");
    AddTranslation("fr", "Channel", L"Chaîne");
    AddTranslation("en", "by", L"by");
    AddTranslation("fr", "by", L"par");
    AddTranslation("en", "view", L"view");
    AddTranslation("fr", "view", L"vue");
    AddTranslation("en", "views", L"views");
    AddTranslation("fr", "views", L"vues");

    AddTranslation("en", "&Time:", L"&Time:");
    AddTranslation("fr", "&Time:", L"&Heure :");

    AddTranslation("en", "&Repeat:", L"&Repeat:");
    AddTranslation("fr", "&Repeat:", L"&Répéter :");

    AddTranslation("en", "D&uration:", L"D&uration:");
    AddTranslation("fr", "D&uration:", L"D&urée :");

    AddTranslation("en", "minutes (0 = no limit)", L"minutes (0 = no limit)");
    AddTranslation("fr", "minutes (0 = no limit)", L"minutes (0 = pas de limite)");

    AddTranslation("en", "S&top:", L"S&top:");
    AddTranslation("fr", "S&top:", L"Arrê&t :");

    AddTranslation("en", "&Enabled", L"&Enabled");
    AddTranslation("fr", "&Enabled", L"&Activé");

    // Scheduler combo items (set in code via CB_ADDSTRING)
    AddTranslation("en", "Playback", L"Playback");
    AddTranslation("fr", "Playback", L"Lecture");

    AddTranslation("en", "Recording", L"Recording");
    AddTranslation("fr", "Recording", L"Enregistrement");

    AddTranslation("en", "Both", L"Both");
    AddTranslation("fr", "Both", L"Les deux");

    // Bookmarks filter combo
    AddTranslation("en", "Current file", L"Current file");
    AddTranslation("fr", "Current file", L"Fichier actuel");

    AddTranslation("en", "All bookmarks", L"All bookmarks");
    AddTranslation("fr", "All bookmarks", L"Tous les signets");

    // ===================================================================
    // DIALOG: IDD_TAG_VIEW - "Tag"
    // ===================================================================
    AddTranslation("en", "Tag", L"Tag");
    AddTranslation("fr", "Tag", L"Métadonnée");

    // ===================================================================
    // DIALOG: IDD_PLAYLIST - "Playlist Manager"
    // ===================================================================
    AddTranslation("en", "Playlist Manager", L"Playlist Manager");
    AddTranslation("fr", "Playlist Manager", L"Gestionnaire de liste de lecture");

    AddTranslation("en", "&Save...", L"&Save...");
    AddTranslation("fr", "&Save...", L"Enregi&strer...");

    AddTranslation("en", "Left/Right: Seek  |  Alt+Up/Down: Move  |  Delete: Remove  |  Enter: Play  |  Ctrl+S: Save  |  F2: Rename  |  Esc: Close",
                   L"Left/Right: Seek  |  Alt+Up/Down: Move  |  Delete: Remove  |  Enter: Play  |  Ctrl+S: Save  |  F2: Rename  |  Esc: Close");
    AddTranslation("fr", "Left/Right: Seek  |  Alt+Up/Down: Move  |  Delete: Remove  |  Enter: Play  |  Ctrl+S: Save  |  F2: Rename  |  Esc: Close",
                   L"Gauche/Droite : Se déplacer dans le morceau  |  Alt+Haut/Bas : Déplacer  |  Suppr : Retirer  |  Entrée : Lire  |  Ctrl+S : Enregistrer  |  F2 : Renommer  |  Échap : Fermer");

    // ===================================================================
    // DIALOG: IDD_TRACK_LIST - "Track list" (.cue sheet, v2.34)
    // + Playback-menu items
    // ===================================================================
    AddTranslation("en", "Track list", L"Track list");
    AddTranslation("fr", "Track list", L"Liste des pistes");
    AddTranslation("en", "Track &list...", L"Track &list...");
    AddTranslation("fr", "Track &list...", L"&Liste des pistes...");
    AddTranslation("en", "Announce &current track", L"Announce &current track");
    AddTranslation("fr", "Announce &current track", L"Annoncer la piste &courante");
    AddTranslation("en", "Enter: Jump to track  |  Ctrl+F: Find  |  F3: Next  |  Esc: Close",
                   L"Enter: Jump to track  |  Ctrl+F: Find  |  F3: Next  |  Esc: Close");
    AddTranslation("fr", "Enter: Jump to track  |  Ctrl+F: Find  |  F3: Next  |  Esc: Close",
                   L"Entrée : Aller à la piste  |  Ctrl+F : Rechercher  |  F3 : Suivant  |  Échap : Fermer");

    // DIALOG: IDD_CUE_SEARCH - "Find track" (.cue track list search, v2.36)
    AddTranslation("en", "Find track", L"Find track");
    AddTranslation("fr", "Find track", L"Rechercher une piste");

    // ===================================================================
    // DIALOG: IDD_PODCAST - "Podcasts"
    // ===================================================================
    AddTranslation("en", "Podcasts", L"Podcasts");
    AddTranslation("fr", "Podcasts", L"Podcasts");

    AddTranslation("en", "&Subscriptions:", L"&Subscriptions:");
    AddTranslation("fr", "&Subscriptions:", L"A&bonnements :");

    AddTranslation("en", "&Episodes:", L"&Episodes:");
    AddTranslation("fr", "&Episodes:", L"&Épisodes :");

    AddTranslation("en", "Enter = load/play, Delete = unsubscribe, F5 = refresh, Escape = close",
                   L"Enter = load/play, Delete = unsubscribe, F5 = refresh, Escape = close");
    AddTranslation("fr", "Enter = load/play, Delete = unsubscribe, F5 = refresh, Escape = close",
                   L"Entrée = charger/lire, Suppr = se désabonner, F5 = actualiser, Échap = fermer");

    AddTranslation("en", "&Download", L"&Download");
    AddTranslation("fr", "&Download", L"&Télécharger");

    AddTranslation("en", "Download &All", L"Download &All");
    AddTranslation("fr", "Download &All", L"Tout télé&charger");

    AddTranslation("en", "&Export OPML...", L"&Export OPML...");
    AddTranslation("fr", "&Export OPML...", L"&Exporter OPML...");

    AddTranslation("en", "&Refresh", L"&Refresh");
    AddTranslation("fr", "&Refresh", L"Actualise&r");

    AddTranslation("en", "&Search iTunes:", L"&Search iTunes:");
    AddTranslation("fr", "&Search iTunes:", L"&Rechercher sur iTunes :");

    AddTranslation("en", "Enter = show episodes, Escape = close", L"Enter = show episodes, Escape = close");
    AddTranslation("fr", "Enter = show episodes, Escape = close", L"Entrée = voir les épisodes, Échap = fermer");

    AddTranslation("en", "S&ubscribe", L"S&ubscribe");
    AddTranslation("fr", "S&ubscribe", L"S'a&bonner");

    AddTranslation("en", "&Import OPML...", L"&Import OPML...");
    AddTranslation("fr", "&Import OPML...", L"&Importer OPML...");

    AddTranslation("en", "&Add URL...", L"&Add URL...");
    AddTranslation("fr", "&Add URL...", L"&Ajouter une URL...");

    // Tab labels (set in code via TabCtrl_InsertItem)
    AddTranslation("en", "Subscriptions", L"Subscriptions");
    AddTranslation("fr", "Subscriptions", L"Abonnements");

    AddTranslation("en", "Search", L"Search");
    AddTranslation("fr", "Search", L"Rechercher");

    AddTranslation("en", "Favorites", L"Favorites");
    AddTranslation("fr", "Favorites", L"Favoris");

    // Options tabs (set in code)
    AddTranslation("en", "Downloads", L"Downloads");
    AddTranslation("fr", "Downloads", L"Téléchargements");

    AddTranslation("en", "Speech", L"Speech");
    AddTranslation("fr", "Speech", L"Voix");

    AddTranslation("en", "Movement", L"Movement");
    AddTranslation("fr", "Movement", L"Déplacement");

    AddTranslation("en", "Effects", L"Effects");
    AddTranslation("fr", "Effects", L"Effets");

    AddTranslation("en", "Advanced", L"Advanced");
    AddTranslation("fr", "Advanced", L"Avancé");

    AddTranslation("en", "SoundTouch", L"SoundTouch");
    AddTranslation("fr", "SoundTouch", L"SoundTouch");

    AddTranslation("en", "Speedy", L"Speedy");
    AddTranslation("fr", "Speedy", L"Speedy");

    AddTranslation("en", "Signalsmith", L"Signalsmith");
    AddTranslation("fr", "Signalsmith", L"Signalsmith");

    AddTranslation("en", "MIDI", L"MIDI");
    AddTranslation("fr", "MIDI", L"MIDI");

    // ===================================================================
    // DIALOG: IDD_PODCAST_ADD - "Add Podcast"
    // ===================================================================
    AddTranslation("en", "Add Podcast", L"Add Podcast");
    AddTranslation("fr", "Add Podcast", L"Ajouter un podcast");

    AddTranslation("en", "Feed &URL:", L"Feed &URL:");
    AddTranslation("fr", "Feed &URL:", L"&URL du flux :");

    AddTranslation("en", "(RSS feed URL, e.g., https://example.com/feed.xml)",
                   L"(RSS feed URL, e.g., https://example.com/feed.xml)");
    AddTranslation("fr", "(RSS feed URL, e.g., https://example.com/feed.xml)",
                   L"(URL de flux RSS, ex. https://example.com/feed.xml)");

    AddTranslation("en", "&Username:", L"&Username:");
    AddTranslation("fr", "&Username:", L"Nom d'&utilisateur :");

    AddTranslation("en", "&Password:", L"&Password:");
    AddTranslation("fr", "&Password:", L"Mot de &passe :");

    AddTranslation("en", "(Leave blank if feed doesn't require authentication)",
                   L"(Leave blank if feed doesn't require authentication)");
    AddTranslation("fr", "(Leave blank if feed doesn't require authentication)",
                   L"(Laissez vide si le flux ne nécessite pas d'authentification)");

    // ===================================================================
    // DIALOG: IDD_PROGRESS - "Downloading Update"
    // ===================================================================
    AddTranslation("en", "Downloading Update", L"Downloading Update");
    AddTranslation("fr", "Downloading Update", L"Téléchargement de la mise à jour");

    AddTranslation("en", "Preparing download...", L"Preparing download...");
    AddTranslation("fr", "Preparing download...", L"Préparation du téléchargement...");

    // ===================================================================
    // MENU: &Tools (added in v1.41 for the Actions/Keymap system)
    // ===================================================================
    AddTranslation("en", "&Tools", L"&Tools");
    AddTranslation("fr", "&Tools", L"&Outils");

    AddTranslation("en", "&Actions...\tF4", L"&Actions...\tF4");
    AddTranslation("fr", "&Actions...\tF4", L"&Actions...\tF4");

    // ===================================================================
    // DIALOG: IDD_ACTIONS - "Actions" (the F4 keymap editor)
    // ===================================================================
    AddTranslation("en", "Actions", L"Actions");
    AddTranslation("fr", "Actions", L"Actions");

    AddTranslation("en", "Section:", L"Section:");
    AddTranslation("fr", "Section:", L"Section :");

    AddTranslation("en", "Filter:", L"Filter:");
    AddTranslation("fr", "Filter:", L"Filtre :");

    AddTranslation("en", "Actions:", L"Actions:");
    AddTranslation("fr", "Actions:", L"Actions :");

    AddTranslation("en", "Shortcuts for selected action:", L"Shortcuts for selected action:");
    AddTranslation("fr", "Shortcuts for selected action:", L"Raccourcis pour l'action sélectionnée :");

    AddTranslation("en", "&Add...", L"&Add...");
    AddTranslation("fr", "&Add...", L"&Ajouter...");

    AddTranslation("en", "&Edit...", L"&Edit...");
    AddTranslation("fr", "&Edit...", L"&Modifier...");

    AddTranslation("en", "&Delete", L"&Delete");
    AddTranslation("fr", "&Delete", L"&Supprimer");

    AddTranslation("en", "Current keymap:", L"Current keymap:");
    AddTranslation("fr", "Current keymap:", L"Keymap actuel :");

    AddTranslation("en", "&Load...", L"&Load...");
    AddTranslation("fr", "&Load...", L"&Charger...");

    AddTranslation("en", "&Save as...", L"&Save as...");
    AddTranslation("fr", "&Save as...", L"&Enregistrer sous...");

    AddTranslation("en", "&Reset to defaults", L"&Reset to defaults");
    AddTranslation("fr", "&Reset to defaults", L"&Réinitialiser aux défauts");

    AddTranslation("en", "Close", L"Close");
    AddTranslation("fr", "Close", L"Fermer");

    // v1.72 — IDD_ACTIONS keymap combo row + new buttons
    AddTranslation("en", "Keymap:", L"Keymap:");
    AddTranslation("fr", "Keymap:", L"Keymap :");

    AddTranslation("en", "&Import...", L"&Import...");
    AddTranslation("fr", "&Import...", L"&Importer...");

    // Keymap Export button (issue #13). Distinct mnemonic from the action
    // "&Edit..." which also lives in this dialog and would otherwise clash
    // with "&Export..." on Alt+E in English.
    AddTranslation("en", "Ex&port...", L"Ex&port...");
    AddTranslation("fr", "Ex&port...", L"&Exporter...");

    AddTranslation("en", "De&lete", L"De&lete");
    AddTranslation("fr", "De&lete", L"Su&pprimer");

    AddTranslation("en", "&New keymap...", L"&New keymap...");
    AddTranslation("fr", "&New keymap...", L"&Nouveau keymap...");

    // v1.72 — IDD_NEW_KEYMAP_NAME
    AddTranslation("en", "New keymap", L"New keymap");
    AddTranslation("fr", "New keymap", L"Nouveau keymap");

    AddTranslation("en", "Enter name for new keymap:", L"Enter name for new keymap:");
    AddTranslation("fr", "Enter name for new keymap:", L"Nom du nouveau keymap :");

    // ===================================================================
    // DIALOG: IDD_SHORTCUT_ASSIGN - "Assign shortcut"
    // ===================================================================
    AddTranslation("en", "Assign shortcut", L"Assign shortcut");
    AddTranslation("fr", "Assign shortcut", L"Assigner un raccourci");

    AddTranslation("en", "Press the key combination you want to assign:",
                   L"Press the key combination you want to assign:");
    AddTranslation("fr", "Press the key combination you want to assign:",
                   L"Appuyez sur la combinaison de touches à assigner :");

    AddTranslation("en", "Press Backspace alone to clear.",
                   L"Press Backspace alone to clear.");
    AddTranslation("fr", "Press Backspace alone to clear.",
                   L"Appuyez sur Retour arrière seul pour effacer.");

    // ===================================================================
    // Ts() strings used in code (src/actions_window.cpp + src/keymap.cpp +
    // src/keyboard_help.cpp). The English source IS the lookup key.
    // ===================================================================
    AddTranslation("en", "This shortcut is already assigned to",
                   L"This shortcut is already assigned to");
    AddTranslation("fr", "This shortcut is already assigned to",
                   L"Ce raccourci est déjà assigné à");

    AddTranslation("en", "Replace the existing assignment?",
                   L"Replace the existing assignment?");
    AddTranslation("fr", "Replace the existing assignment?",
                   L"Remplacer l'assignation existante ?");

    AddTranslation("en", "This shortcut is already assigned. Replace it?",
                   L"This shortcut is already assigned. Replace it?");
    AddTranslation("fr", "This shortcut is already assigned. Replace it?",
                   L"Ce raccourci est déjà assigné. Le remplacer ?");

    AddTranslation("en", "Shortcut conflict", L"Shortcut conflict");
    AddTranslation("fr", "Shortcut conflict", L"Conflit de raccourci");

    AddTranslation("en", "Could not load keymap", L"Could not load keymap");
    AddTranslation("fr", "Could not load keymap", L"Impossible de charger le keymap");

    AddTranslation("en", "Could not save keymap", L"Could not save keymap");
    AddTranslation("fr", "Could not save keymap", L"Impossible d'enregistrer le keymap");

    AddTranslation("en", "Reset all shortcuts to the regional default for this keyboard layout?",
                   L"Reset all shortcuts to the regional default for this keyboard layout?");
    AddTranslation("fr", "Reset all shortcuts to the regional default for this keyboard layout?",
                   L"Réinitialiser tous les raccourcis au défaut régional pour votre clavier ?");

    AddTranslation("en", "no action assigned", L"no action assigned");
    AddTranslation("fr", "no action assigned", L"aucune action assignée");

    // -------------------------------------------------------------------
    // Find-by-shortcut dialog (IDD_FIND_SHORTCUT + the trigger button)
    // -------------------------------------------------------------------
    AddTranslation("en", "Find &shortcut...", L"Find &shortcut...");
    AddTranslation("fr", "Find &shortcut...", L"Rechercher un &raccourci...");

    AddTranslation("en", "Find shortcut", L"Find shortcut");
    AddTranslation("fr", "Find shortcut", L"Rechercher un raccourci");

    AddTranslation("en", "Press the shortcut you want to find:",
                   L"Press the shortcut you want to find:");
    AddTranslation("fr", "Press the shortcut you want to find:",
                   L"Appuyez sur le raccourci à rechercher :");

    AddTranslation("en", "Then press Tab to the Search button.",
                   L"Then press Tab to the Search button.");
    AddTranslation("fr", "Then press Tab to the Search button.",
                   L"Puis appuyez sur Tab pour atteindre le bouton Rechercher.");

    AddTranslation("en", "&Search", L"&Search");
    AddTranslation("fr", "&Search", L"&Rechercher");

    AddTranslation("en", "No action is assigned to this shortcut in this section.",
                   L"No action is assigned to this shortcut in this section.");
    AddTranslation("fr", "No action is assigned to this shortcut in this section.",
                   L"Aucune action n'est assignée à ce raccourci dans cette section.");
}

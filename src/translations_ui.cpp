// translations_ui.cpp — French translations for user-visible UI strings.
//
// All keys are the original English source text exactly as it appears in
// the C++ source files (the T()/Ts() lookup uses the English string as the
// key). The English entries are mostly identity mappings; they exist so
// LocalizeDialog() / LocalizeMenu() find a translation and replace text
// in-place (which also keeps any stale legacy text in the .rc in sync).

#include "mediaaccess/translations.h"

void RegisterUiTranslations() {
    // ============================================================
    // Options dialog — tab names
    // ============================================================
    AddTranslation("en", "Playback",        L"Playback");
    AddTranslation("fr", "Playback",        L"Lecture");
    AddTranslation("en", "Recording",       L"Recording");
    AddTranslation("fr", "Recording",       L"Enregistrement");

    // v1.94 — recording source (Options tab + Cycle source action announcements).
    AddTranslation("en", "Recording source", L"Recording source");
    AddTranslation("fr", "Recording source", L"Source d'enregistrement");
    AddTranslation("en", "MediaAccess output", L"MediaAccess output");
    AddTranslation("fr", "MediaAccess output", L"Sortie MediaAccess");
    AddTranslation("en", "Windows system output", L"Windows system output");
    AddTranslation("fr", "Windows system output", L"Sortie système Windows");
    AddTranslation("en", "System device", L"System device");
    AddTranslation("fr", "System device", L"Périphérique système");
    AddTranslation("en", "Automatic (follow MediaAccess output)",
                   L"Automatic (follow MediaAccess output)");
    AddTranslation("fr", "Automatic (follow MediaAccess output)",
                   L"Automatique (suit la sortie MediaAccess)");
    AddTranslation("en", "Recording source: Windows system",
                   L"Recording source: Windows system");
    AddTranslation("fr", "Recording source: Windows system",
                   L"Source d'enregistrement : système Windows");
    AddTranslation("en", "Recording source: MediaAccess output",
                   L"Recording source: MediaAccess output");
    AddTranslation("fr", "Recording source: MediaAccess output",
                   L"Source d'enregistrement : sortie MediaAccess");
    AddTranslation("en", "Cannot change recording source while recording",
                   L"Cannot change recording source while recording");
    AddTranslation("fr", "Cannot change recording source while recording",
                   L"Impossible de changer la source pendant un enregistrement");
    // v1.94 — status bar indicator for an active system capture.
    AddTranslation("en", "REC system", L"REC system");
    AddTranslation("fr", "REC system", L"REC système");
    AddTranslation("en", "REC system (paused)", L"REC system (paused)");
    AddTranslation("fr", "REC system (paused)", L"REC système (pause)");
    // v1.94 — device-lost notification (posted from the capture engine watchdog).
    AddTranslation("en", "Recording stopped, device lost",
                   L"Recording stopped, device lost");
    AddTranslation("fr", "Recording stopped, device lost",
                   L"Enregistrement arrêté, périphérique perdu");
    AddTranslation("en", "Downloads",       L"Downloads");
    AddTranslation("fr", "Downloads",       L"Téléchargements");
    AddTranslation("en", "Speech",          L"Speech");
    AddTranslation("fr", "Speech",          L"Parole");
    AddTranslation("en", "Movement",        L"Movement");
    AddTranslation("fr", "Movement",        L"Déplacement");
    AddTranslation("en", "Effects",         L"Effects");
    AddTranslation("fr", "Effects",         L"Effets");
    AddTranslation("en", "Advanced",        L"Advanced");
    AddTranslation("fr", "Advanced",        L"Avancé");
    AddTranslation("en", "YouTube",         L"YouTube");
    AddTranslation("fr", "YouTube",         L"YouTube");
    AddTranslation("en", "SoundTouch",      L"SoundTouch");
    AddTranslation("fr", "SoundTouch",      L"SoundTouch");
    AddTranslation("en", "Speedy",          L"Speedy");
    AddTranslation("fr", "Speedy",          L"Speedy");
    AddTranslation("en", "Signalsmith",     L"Signalsmith");
    AddTranslation("fr", "Signalsmith",     L"Signalsmith");
    AddTranslation("en", "MIDI",            L"MIDI");
    AddTranslation("fr", "MIDI",            L"MIDI");

    // v1.88: accessible name for the tab control itself, read by NVDA when
    // the dialog opens. Matches the IDC_TAB window text set in MediaAccess.rc.
    AddTranslation("en", "Category",        L"Category");
    AddTranslation("fr", "Category",        L"Catégorie");

    // ============================================================
    // Options dialog — labels and controls (matched to .rc text so
    // LocalizeDialog() finds them when scanning child windows).
    // ============================================================
    AddTranslation("en", "Options",                                 L"Options");
    AddTranslation("fr", "Options",                                 L"Options");
    AddTranslation("en", "&Output device:",                         L"&Output device:");
    AddTranslation("fr", "&Output device:",                         L"Sortie audio :");
    AddTranslation("en", "&Allow volume above 100%",                L"&Allow volume above 100%");
    AddTranslation("fr", "&Allow volume above 100%",                L"&Autoriser le volume au-dessus de 100 %");
    AddTranslation("en", "&Remember playback state on exit",        L"&Remember playback state on exit");
    AddTranslation("fr", "&Remember playback state on exit",        L"&Mémoriser l'état de lecture à la sortie");
    AddTranslation("en", "Remember p&osition if longer than:",      L"Remember p&osition if longer than:");
    AddTranslation("fr", "Remember p&osition if longer than:",      L"Reprendre si plus long que :");
    AddTranslation("en", "&Bring window to front when opening files",   L"&Bring window to front when opening files");
    AddTranslation("fr", "&Bring window to front when opening files",   L"&Mettre la fenêtre au premier plan à l'ouverture");
    AddTranslation("en", "&Load all files in folder when opening single file", L"&Load all files in folder when opening single file");
    AddTranslation("fr", "&Load all files in folder when opening single file", L"&Charger tous les fichiers du dossier à l'ouverture d'un seul");
    AddTranslation("en", "&Minimize to system tray",                L"&Minimize to system tray");
    AddTranslation("fr", "&Minimize to system tray",                L"&Réduire dans la zone de notification");
    AddTranslation("en", "Show &track name in window title",        L"Show &track name in window title");
    AddTranslation("fr", "Show &track name in window title",        L"Afficher le nom de la &piste dans le titre");
    AddTranslation("en", "Auto-ad&vance to next playlist item",     L"Auto-ad&vance to next playlist item");
    AddTranslation("fr", "Auto-ad&vance to next playlist item",     L"Lecture auto de l'élément suivant");
    AddTranslation("en", "&Follow playback in playlist dialog",     L"&Follow playback in playlist dialog");
    AddTranslation("fr", "&Follow playback in playlist dialog",     L"&Suivre la lecture dans la liste");
    AddTranslation("en", "Check for &updates on startup",           L"Check for &updates on startup");
    AddTranslation("fr", "Check for &updates on startup",           L"Vérifier les mises à jo&ur au démarrage");
    AddTranslation("en", "Allow &multiple instances",               L"Allow &multiple instances");
    AddTranslation("fr", "Allow &multiple instances",               L"Autoriser plusieurs &instances");
    AddTranslation("en", "Register all supported &file types",      L"Register all supported &file types");
    AddTranslation("fr", "Register all supported &file types",      L"Associer tous les types de &fichiers pris en charge");
    AddTranslation("en", "Re&wind on pause (ms):",                  L"Re&wind on pause (ms):");
    AddTranslation("fr", "Re&wind on pause (ms):",                  L"Re&tour en arrière à la pause (ms) :");
    AddTranslation("en", "Volu&me step:",                           L"Volu&me step:");
    AddTranslation("fr", "Volu&me step:",                           L"Pas de volu&me :");
    AddTranslation("en", "Lan&guage:",                              L"Lan&guage:");
    AddTranslation("fr", "Lan&guage:",                              L"Lan&gue :");

    // Recording tab
    AddTranslation("en", "Record audio output to file. Press R to toggle recording.",
                         L"Record audio output to file. Press R to toggle recording.");
    AddTranslation("fr", "Record audio output to file. Press R to toggle recording.",
                         L"Enregistrer la sortie audio dans un fichier. Appuyez sur R pour activer.");
    AddTranslation("en", "&Output folder:",                         L"&Output folder:");
    AddTranslation("fr", "&Output folder:",                         L"D&ossier de sortie :");
    AddTranslation("en", "&Browse...",                              L"&Browse...");
    AddTranslation("fr", "&Browse...",                              L"&Parcourir...");
    AddTranslation("en", "Filename &template:",                     L"Filename &template:");
    AddTranslation("fr", "Filename &template:",                     L"Modèle de nom de fichier :");
    AddTranslation("en", "(Uses strftime format: %Y=year, %m=month, %d=day, %H=hour, %M=min, %S=sec)",
                         L"(Available: {year}, {month}, {day}, {hour}, {minute}, {second})");
    AddTranslation("fr", "(Uses strftime format: %Y=year, %m=month, %d=day, %H=hour, %M=min, %S=sec)",
                         L"(Disponibles : {année}, {mois}, {jour}, {heure}, {minute}, {seconde})");
    AddTranslation("en", "&Format:",                                L"&Format:");
    AddTranslation("fr", "&Format:",                                L"&Format :");
    AddTranslation("en", "&Bitrate:",                               L"&Bitrate:");
    AddTranslation("fr", "&Bitrate:",                               L"Dé&bit :");
    AddTranslation("en", "(Bitrate only applies to MP3 and OGG formats)",
                         L"(Bitrate only applies to MP3 and OGG formats)");
    AddTranslation("fr", "(Bitrate only applies to MP3 and OGG formats)",
                         L"(Le débit s'applique uniquement aux formats MP3 et OGG)");

    // Downloads tab
    AddTranslation("en", "Configure podcast episode download settings.",
                         L"Configure podcast episode download settings.");
    AddTranslation("fr", "Configure podcast episode download settings.",
                         L"Configurer les paramètres de téléchargement des épisodes.");
    AddTranslation("en", "&Downloads folder:",                      L"&Downloads folder:");
    AddTranslation("fr", "&Downloads folder:",                      L"Dossier de télé&chargement :");
    AddTranslation("en", "&Organize downloads into folders by feed title",
                         L"&Organize downloads into folders by feed title");
    AddTranslation("fr", "&Organize downloads into folders by feed title",
                         L"&Organiser les téléchargements en dossiers par flux");

    // Speech tab
    AddTranslation("en", "Configure speech feedback for various events.",
                         L"Configure speech feedback for various events.");
    AddTranslation("fr", "Configure speech feedback for various events.",
                         L"Configurer la voix pour divers événements.");
    AddTranslation("en", "&Announce track changes",                 L"&Announce track changes");
    AddTranslation("fr", "&Announce track changes",                 L"&Annoncer les changements de piste");
    AddTranslation("en", "Speak &volume when adjusted",             L"Speak &volume when adjusted");
    AddTranslation("fr", "Speak &volume when adjusted",             L"Annoncer le &volume lors du réglage");
    AddTranslation("en", "Speak &effect value when adjusted",       L"Speak &effect value when adjusted");
    AddTranslation("fr", "Speak &effect value when adjusted",       L"Annoncer la valeur d'&effet lors du réglage");

    // Movement tab
    AddTranslation("en", "Seek amounts (use , and . to cycle):",    L"Seek amounts (use , and . to cycle):");
    AddTranslation("fr", "Seek amounts (use , and . to cycle):",    L"Pas de recherche (utilisez , et . pour parcourir) :");
    AddTranslation("en", "&1 second",                               L"&1 second");
    AddTranslation("fr", "&1 second",                               L"&1 seconde");
    AddTranslation("en", "&5 seconds",                              L"&5 seconds");
    AddTranslation("fr", "&5 seconds",                              L"&5 secondes");
    AddTranslation("en", "1&0 seconds",                             L"1&0 seconds");
    AddTranslation("fr", "1&0 seconds",                             L"1&0 secondes");
    AddTranslation("en", "&30 seconds",                             L"&30 seconds");
    AddTranslation("fr", "&30 seconds",                             L"&30 secondes");
    AddTranslation("en", "1 &minute",                               L"1 &minute");
    AddTranslation("fr", "1 &minute",                               L"1 &minute");
    AddTranslation("en", "5 m&inutes",                              L"5 m&inutes");
    AddTranslation("fr", "5 m&inutes",                              L"5 m&inutes");
    AddTranslation("en", "10 min&utes",                             L"10 min&utes");
    AddTranslation("fr", "10 min&utes",                             L"10 min&utes");
    AddTranslation("en", "3&0 minutes",                             L"3&0 minutes");
    AddTranslation("fr", "3&0 minutes",                             L"3&0 minutes");
    AddTranslation("en", "1 &hour",                                 L"1 &hour");
    AddTranslation("fr", "1 &hour",                                 L"1 &heure");
    AddTranslation("en", "1 &track",                                L"1 &track");
    AddTranslation("fr", "1 &track",                                L"1 pis&te");
    AddTranslation("en", "5 t&racks",                               L"5 t&racks");
    AddTranslation("fr", "5 t&racks",                               L"5 pist&es");
    AddTranslation("en", "10 trac&ks",                              L"10 trac&ks");
    AddTranslation("fr", "10 trac&ks",                              L"10 pistes");
    AddTranslation("en", "1 c&hapter (if available)",               L"1 c&hapter (if available)");
    AddTranslation("fr", "1 c&hapter (if available)",               L"1 c&hapitre (si disponible)");

    AddTranslation("en", "&Add...",                                 L"&Add...");
    AddTranslation("fr", "&Add...",                                 L"&Ajouter...");
    AddTranslation("en", "&Edit...",                                L"&Edit...");
    AddTranslation("fr", "&Edit...",                                L"&Modifier...");
    AddTranslation("en", "&Remove",                                 L"&Remove");
    AddTranslation("fr", "&Remove",                                 L"&Retirer");

    // Effects tab
    AddTranslation("en", "Stream effects ([ ] to cycle, Up/Down to adjust):",
                         L"Stream effects ([ ] to cycle, Up/Down to adjust):");
    AddTranslation("fr", "Stream effects ([ ] to cycle, Up/Down to adjust):",
                         L"Effets de flux ([ ] pour parcourir, Haut/Bas pour ajuster) :");
    AddTranslation("en", "&Volume (0-400%)",                        L"&Volume (0-400%)");
    AddTranslation("fr", "&Volume (0-400%)",                        L"&Volume (0-400 %)");
    AddTranslation("en", "&Pitch (-12 to +12 semitones)",           L"&Pitch (-12 to +12 semitones)");
    AddTranslation("fr", "&Pitch (-12 to +12 semitones)",           L"&Hauteur (-12 à +12 demi-tons)");
    AddTranslation("en", "&Tempo (-50% to +100%)",                  L"&Tempo (-50% to +100%)");
    AddTranslation("fr", "&Tempo (-50% to +100%)",                  L"&Tempo (-50 % à +100 %)");
    AddTranslation("en", "Playback &Rate (0.5x - 2x)",              L"Playback &Rate (0.5x - 2x)");
    AddTranslation("fr", "Playback &Rate (0.5x - 2x)",              L"&Vitesse de lecture (0.5x - 2x)");
    AddTranslation("en", "Step:",                                   L"Step:");
    AddTranslation("fr", "Step:",                                   L"Pas :");
    AddTranslation("en", "DSP effects (enable to add their parameters to cycle list):",
                         L"DSP effects (enable to add their parameters to cycle list):");
    AddTranslation("fr", "DSP effects (enable to add their parameters to cycle list):",
                         L"Effets DSP (activez pour ajouter leurs paramètres) :");
    AddTranslation("en", "Re&verb:",                                L"Re&verb:");
    AddTranslation("fr", "Re&verb:",                                L"Ré&verbération :");
    AddTranslation("en", "&Echo",                                   L"&Echo");
    AddTranslation("fr", "&Echo",                                   L"&Écho");
    AddTranslation("en", "E&Q (Bass/Mid/Treble)",                   L"E&Q (Bass/Mid/Treble)");
    AddTranslation("fr", "E&Q (Bass/Mid/Treble)",                   L"É&galiseur (Graves/Médiums/Aigus)");
    AddTranslation("en", "&Compressor",                             L"&Compressor");
    AddTranslation("fr", "&Compressor",                             L"&Compresseur");
    AddTranslation("en", "&Stereo Width (0-200%)",                  L"&Stereo Width (0-200%)");
    AddTranslation("fr", "&Stereo Width (0-200%)",                  L"&Largeur stéréo (0-200 %)");
    AddTranslation("en", "Ce&nter Cancel (-100 to +100%)",          L"Ce&nter Cancel (-100 to +100%)");
    AddTranslation("fr", "Ce&nter Cancel (-100 to +100%)",          L"A&nnulation du centre (-100 à +100 %)");
    AddTranslation("en", "&3D Audio (HRTF/Binaural)",               L"&3D Audio (HRTF/Binaural)");
    AddTranslation("fr", "&3D Audio (HRTF/Binaural)",               L"Audio &3D (HRTF/Binaural)");
    AddTranslation("en", "Co&nvolution Reverb",                     L"Co&nvolution Reverb");
    AddTranslation("fr", "Co&nvolution Reverb",                     L"Réverbération par co&nvolution");
    AddTranslation("en", "IR File:",                                L"IR File:");
    AddTranslation("fr", "IR File:",                                L"Fichier IR :");

    // Advanced tab
    AddTranslation("en", "Audio buffer settings (changes apply on next file load):",
                         L"Audio buffer settings (changes apply on next file load):");
    AddTranslation("fr", "Audio buffer settings (changes apply on next file load):",
                         L"Paramètres de mémoire tampon (effectifs au prochain chargement) :");
    AddTranslation("en", "&Buffer size:",                           L"&Buffer size:");
    AddTranslation("fr", "&Buffer size:",                           L"Taille de la mémoire tam&pon :");
    AddTranslation("en", "&Update period:",                         L"&Update period:");
    AddTranslation("fr", "&Update period:",                         L"Période de mise à jo&ur :");
    AddTranslation("en", "Lower values reduce latency but may cause audio glitches.",
                         L"Lower values reduce latency but may cause audio glitches.");
    AddTranslation("fr", "Lower values reduce latency but may cause audio glitches.",
                         L"Des valeurs plus basses réduisent la latence mais peuvent causer des coupures.");
    AddTranslation("en", "Tempo/pitch &algorithm (changes apply on next file load):",
                         L"Tempo/pitch &algorithm (changes apply on next file load):");
    AddTranslation("fr", "Tempo/pitch &algorithm (changes apply on next file load):",
                         L"&Algorithme tempo/hauteur (effectif au prochain chargement) :");
    AddTranslation("en", "EQ frequencies (Hz) - changes apply on next EQ enable:",
                         L"EQ frequencies (Hz) - changes apply on next EQ enable:");
    AddTranslation("fr", "EQ frequencies (Hz) - changes apply on next EQ enable:",
                         L"Fréquences EQ (Hz) — effectives à la prochaine activation :");
    AddTranslation("en", "Bass (20-500):",                          L"Bass (20-500):");
    AddTranslation("fr", "Bass (20-500):",                          L"Graves (20-500) :");
    AddTranslation("en", "Mid (200-5k):",                           L"Mid (200-5k):");
    AddTranslation("fr", "Mid (200-5k):",                           L"Médiums (200-5k) :");
    AddTranslation("en", "Treble (2k-20k):",                        L"Treble (2k-20k):");
    AddTranslation("fr", "Treble (2k-20k):",                        L"Aigus (2k-20k) :");
    AddTranslation("en", "&Legacy volume (faster, but affects recordings)",
                         L"&Legacy volume (faster, but affects recordings)");
    AddTranslation("fr", "&Legacy volume (faster, but affects recordings)",
                         L"Vo&lume hérité (plus rapide, mais affecte les enregistrements)");
    AddTranslation("en", "Disable &batch delay (only catches one file at a time)",
                         L"Disable &batch delay (only catches one file at a time)");
    AddTranslation("fr", "Disable &batch delay (only catches one file at a time)",
                         L"Désactiver le délai de regroupement (un fichier à la fois)");
    AddTranslation("en", "Reset station/podcast &order to alphabetical",
                         L"Reset station/podcast &order to alphabetical");
    AddTranslation("fr", "Reset station/podcast &order to alphabetical",
                         L"Réinitialiser l'&ordre des stations/podcasts (alphabétique)");

    // YouTube tab
    // (No hardcoded user-facing strings beyond the labels managed via .rc)

    // Status bar / window state
    AddTranslation("en", "Playing",          L"Playing");
    AddTranslation("fr", "Playing",          L"Lecture");
    AddTranslation("en", "Paused",           L"Paused");
    AddTranslation("fr", "Paused",           L"En pause");
    AddTranslation("en", "Stopped",          L"Stopped");
    AddTranslation("fr", "Stopped",          L"Arrêté");
    AddTranslation("en", "Video",            L"Video");
    AddTranslation("fr", "Video",            L"Vidéo");
    AddTranslation("en", "Vol",              L"Vol");
    AddTranslation("fr", "Vol",              L"Vol");
    AddTranslation("en", "REC",              L"REC");
    AddTranslation("fr", "REC",              L"ENR");
    AddTranslation("en", "REC (paused)",     L"REC (paused)");
    AddTranslation("fr", "REC (paused)",     L"ENR (pause)");

    // ============================================================
    // ui.cpp — Speech and dialog strings
    // ============================================================
    AddTranslation("en", "files loaded",     L"files loaded");
    AddTranslation("fr", "files loaded",     L"fichiers chargés");
    AddTranslation("en", "No audio files found", L"No audio files found");
    AddTranslation("fr", "No audio files found", L"Aucun fichier audio trouvé");
    AddTranslation("en", "Saved preset",     L"Saved preset");
    AddTranslation("fr", "Saved preset",     L"Préréglage enregistré");
    AddTranslation("en", "(No presets saved)", L"(No presets saved)");
    AddTranslation("fr", "(No presets saved)", L"(Aucun préréglage enregistré)");
    AddTranslation("en", "&Delete preset",   L"&Delete preset");
    AddTranslation("fr", "&Delete preset",   L"&Supprimer le préréglage");
    AddTranslation("en", "&Save current as new preset...",
                         L"&Save current as new preset...");
    AddTranslation("fr", "&Save current as new preset...",
                         L"&Enregistrer comme nouveau préréglage...");
    AddTranslation("en", "Song copied",      L"Song copied");
    AddTranslation("fr", "Song copied",      L"Chanson copiée");
    AddTranslation("en", "Clear all song history?", L"Clear all song history?");
    AddTranslation("fr", "Clear all song history?", L"Effacer tout l'historique des chansons ?");
    AddTranslation("en", "Song History",     L"Song History");
    AddTranslation("fr", "Song History",     L"Historique des chansons");
    AddTranslation("en", "This item cannot be replayed",
                         L"This item cannot be replayed");
    AddTranslation("fr", "This item cannot be replayed",
                         L"Cet élément ne peut pas être relancé");
    AddTranslation("en", "Select folder to add to playlist",
                         L"Select folder to add to playlist");
    AddTranslation("fr", "Select folder to add to playlist",
                         L"Sélectionner un dossier à ajouter à la liste");

    // ============================================================
    // ui_options.cpp specific
    // ============================================================
    AddTranslation("en", "Order reset to alphabetical",
                         L"Order reset to alphabetical");
    AddTranslation("fr", "Order reset to alphabetical",
                         L"Ordre réinitialisé (alphabétique)");
    AddTranslation("en", "Language change will fully apply after restart.",
                         L"Language change will fully apply after restart.");
    AddTranslation("fr", "Language change will fully apply after restart.",
                         L"Le changement de langue sera pleinement appliqué après redémarrage.");
    AddTranslation("en", "Select recording output folder",
                         L"Select recording output folder");
    AddTranslation("fr", "Select recording output folder",
                         L"Sélectionner le dossier d'enregistrement");
    AddTranslation("en", "Select downloads folder",
                         L"Select downloads folder");
    AddTranslation("fr", "Select downloads folder",
                         L"Sélectionner le dossier de téléchargement");
    AddTranslation("en", "Select SoundFont file",
                         L"Select SoundFont file");
    AddTranslation("fr", "Select SoundFont file",
                         L"Sélectionner un fichier SoundFont");
    AddTranslation("en", "Select Impulse Response file",
                         L"Select Impulse Response file");
    AddTranslation("fr", "Select Impulse Response file",
                         L"Sélectionner un fichier de réponse impulsionnelle");

    // ============================================================
    // ui_scheduler.cpp
    // ============================================================
    AddTranslation("en", "Scheduled event ended",       L"Scheduled event ended");
    AddTranslation("fr", "Scheduled event ended",       L"Événement planifié terminé");
    AddTranslation("en", "Scheduled playback ended",    L"Scheduled playback ended");
    AddTranslation("fr", "Scheduled playback ended",    L"Lecture planifiée terminée");
    AddTranslation("en", "Scheduled recording ended",   L"Scheduled recording ended");
    AddTranslation("fr", "Scheduled recording ended",   L"Enregistrement planifié terminé");
    AddTranslation("en", "Scheduled event:",            L"Scheduled event:");
    AddTranslation("fr", "Scheduled event:",            L"Événement planifié :");
    AddTranslation("en", "Enabled",                     L"Enabled");
    AddTranslation("fr", "Enabled",                     L"Activé");
    AddTranslation("en", "Disabled",                    L"Disabled");
    AddTranslation("fr", "Disabled",                    L"Désactivé");
    AddTranslation("en", "Schedule removed",            L"Schedule removed");
    AddTranslation("fr", "Schedule removed",            L"Planification supprimée");
    AddTranslation("en", "Schedule added",              L"Schedule added");
    AddTranslation("fr", "Schedule added",              L"Planification ajoutée");
    AddTranslation("en", "Schedule updated",            L"Schedule updated");
    AddTranslation("fr", "Schedule updated",            L"Planification mise à jour");
    AddTranslation("en", "No schedule selected",        L"No schedule selected");
    AddTranslation("fr", "No schedule selected",        L"Aucune planification sélectionnée");
    AddTranslation("en", "Edit Scheduled Event",        L"Edit Scheduled Event");
    AddTranslation("fr", "Edit Scheduled Event",        L"Modifier l'événement planifié");
    AddTranslation("en", "Add Scheduled Event",         L"Add Scheduled Event");
    AddTranslation("fr", "Add Scheduled Event",         L"Ajouter un événement planifié");
    AddTranslation("en", "File",                        L"File");
    AddTranslation("fr", "File",                        L"Fichier");
    AddTranslation("en", "Radio",                       L"Radio");
    AddTranslation("fr", "Radio",                       L"Radio");
    AddTranslation("en", "Both",                        L"Both");
    AddTranslation("fr", "Both",                        L"Les deux");
    AddTranslation("en", "Once",                        L"Once");
    AddTranslation("fr", "Once",                        L"Une fois");
    AddTranslation("en", "Daily",                       L"Daily");
    AddTranslation("fr", "Daily",                       L"Quotidien");
    AddTranslation("en", "Weekly",                      L"Weekly");
    AddTranslation("fr", "Weekly",                      L"Hebdomadaire");
    AddTranslation("en", "Weekdays",                    L"Weekdays");
    AddTranslation("fr", "Weekdays",                    L"Jours de semaine");
    AddTranslation("en", "Weekends",                    L"Weekends");
    AddTranslation("fr", "Weekends",                    L"Week-ends");
    AddTranslation("en", "Monthly",                     L"Monthly");
    AddTranslation("fr", "Monthly",                     L"Mensuel");
    AddTranslation("en", "Playback only",               L"Playback only");
    AddTranslation("fr", "Playback only",               L"Lecture seule");
    AddTranslation("en", "Recording only",              L"Recording only");
    AddTranslation("fr", "Recording only",              L"Enregistrement seul");
    AddTranslation("en", "Select Audio File",           L"Select Audio File");
    AddTranslation("fr", "Select Audio File",           L"Sélectionner un fichier audio");
    AddTranslation("en", "Please enter a name.",        L"Please enter a name.");
    AddTranslation("fr", "Please enter a name.",        L"Veuillez entrer un nom.");
    AddTranslation("en", "Please select a file.",       L"Please select a file.");
    AddTranslation("fr", "Please select a file.",       L"Veuillez sélectionner un fichier.");
    AddTranslation("en", "Please select a radio station.", L"Please select a radio station.");
    AddTranslation("fr", "Please select a radio station.", L"Veuillez sélectionner une station radio.");
    AddTranslation("en", "Add Schedule",                L"Add Schedule");
    AddTranslation("fr", "Add Schedule",                L"Ajouter une planification");
    AddTranslation("en", "Edit Schedule",               L"Edit Schedule");
    AddTranslation("fr", "Edit Schedule",               L"Modifier la planification");
    AddTranslation("en", "Failed to update scheduled event.", L"Failed to update scheduled event.");
    AddTranslation("fr", "Failed to update scheduled event.", L"Échec de la mise à jour de l'événement planifié.");
    AddTranslation("en", "Failed to add scheduled event.",    L"Failed to add scheduled event.");
    AddTranslation("fr", "Failed to add scheduled event.",    L"Échec de l'ajout de l'événement planifié.");

    // ============================================================
    // ui_bookmarks.cpp
    // ============================================================
    AddTranslation("en", "Bookmark removed",            L"Bookmark removed");
    AddTranslation("fr", "Bookmark removed",            L"Signet supprimé");
    AddTranslation("en", "Current file",                L"Current file");
    AddTranslation("fr", "Current file",                L"Fichier courant");
    AddTranslation("en", "All bookmarks",               L"All bookmarks");
    AddTranslation("fr", "All bookmarks",               L"Tous les signets");

    // ============================================================
    // ui_playlist.cpp
    // ============================================================
    AddTranslation("en", "removed",                     L"removed");
    AddTranslation("fr", "removed",                     L"retirés");
    AddTranslation("en", "files pasted",                L"files pasted");
    AddTranslation("fr", "files pasted",                L"fichiers collés");
    AddTranslation("en", "Playlist is empty.",          L"Playlist is empty.");
    AddTranslation("fr", "Playlist is empty.",          L"La liste de lecture est vide.");
    AddTranslation("en", "Save Playlist",               L"Save Playlist");
    AddTranslation("fr", "Save Playlist",               L"Enregistrer la liste");
    AddTranslation("en", "Could not rename the playlist", L"Could not rename the playlist");
    AddTranslation("fr", "Could not rename the playlist", L"Impossible de renommer la liste");
    AddTranslation("en", "First,",                      L"First,");
    AddTranslation("fr", "First,",                      L"Premier,");
    AddTranslation("en", "Last,",                       L"Last,");
    AddTranslation("fr", "Last,",                       L"Dernier,");
    AddTranslation("en", "tracks",                      L"tracks");
    AddTranslation("fr", "tracks",                      L"pistes");
    AddTranslation("en", "No playlist selected",        L"No playlist selected");
    AddTranslation("fr", "No playlist selected",        L"Aucune liste sélectionnée");
    AddTranslation("en", "Playlist removed from the list", L"Playlist removed from the list");
    AddTranslation("fr", "Playlist removed from the list", L"Liste retirée du menu");
    AddTranslation("en", "Delete this playlist file from the disk as well?", L"Delete this playlist file from the disk as well?");
    AddTranslation("fr", "Delete this playlist file from the disk as well?", L"Supprimer aussi le fichier de la liste sur le disque ?");
    AddTranslation("en", "Delete playlist",             L"Delete playlist");
    AddTranslation("fr", "Delete playlist",             L"Supprimer la liste");
    AddTranslation("en", "Could not delete the file",   L"Could not delete the file");
    AddTranslation("fr", "Could not delete the file",   L"Impossible de supprimer le fichier");
    AddTranslation("en", "playlists added",             L"playlists added");
    AddTranslation("fr", "playlists added",             L"listes ajoutées");
    AddTranslation("en", "No playlist in clipboard",    L"No playlist in clipboard");
    AddTranslation("fr", "No playlist in clipboard",    L"Aucune liste dans le presse-papiers");
    AddTranslation("en", "Playlist saved",              L"Playlist saved");
    AddTranslation("fr", "Playlist saved",              L"Liste enregistrée");
    AddTranslation("en", "Failed to save playlist.",    L"Failed to save playlist.");
    AddTranslation("fr", "Failed to save playlist.",    L"Échec de l'enregistrement de la liste.");
    AddTranslation("en", "Error",                       L"Error");
    AddTranslation("fr", "Error",                       L"Erreur");

    // ============================================================
    // effects.cpp
    // ============================================================
    AddTranslation("en", "3D Audio Error",              L"3D Audio Error");
    AddTranslation("fr", "3D Audio Error",              L"Erreur audio 3D");
    AddTranslation("en", "No parameters available",     L"No parameters available");
    AddTranslation("fr", "No parameters available",     L"Aucun paramètre disponible");
    AddTranslation("en", "Not available for live streams", L"Not available for live streams");
    AddTranslation("fr", "Not available for live streams", L"Indisponible pour les flux en direct");

    // ============================================================
    // settings.cpp — seek announcements
    // ============================================================
    AddTranslation("en", "1 chapter",                   L"1 chapter");
    AddTranslation("fr", "1 chapter",                   L"1 chapitre");
    // v1.83 — Spoken label for the new subtitle cycle unit (Spring's request).
    AddTranslation("en", "1 subtitle",                   L"1 subtitle");
    AddTranslation("fr", "1 subtitle",                   L"1 sous-titre");
    AddTranslation("en", "1 second",                    L"1 second");
    AddTranslation("fr", "1 second",                    L"1 seconde");
    AddTranslation("en", "5 seconds",                   L"5 seconds");
    AddTranslation("fr", "5 seconds",                   L"5 secondes");
    AddTranslation("en", "10 seconds",                  L"10 seconds");
    AddTranslation("fr", "10 seconds",                  L"10 secondes");
    AddTranslation("en", "30 seconds",                  L"30 seconds");
    AddTranslation("fr", "30 seconds",                  L"30 secondes");
    AddTranslation("en", "1 minute",                    L"1 minute");
    AddTranslation("fr", "1 minute",                    L"1 minute");
    AddTranslation("en", "5 minutes",                   L"5 minutes");
    AddTranslation("fr", "5 minutes",                   L"5 minutes");
    AddTranslation("en", "10 minutes",                  L"10 minutes");
    AddTranslation("fr", "10 minutes",                  L"10 minutes");
    AddTranslation("en", "20 minutes",                  L"20 minutes");
    AddTranslation("fr", "20 minutes",                  L"20 minutes");
    AddTranslation("en", "30 minutes",                  L"30 minutes");
    AddTranslation("fr", "30 minutes",                  L"30 minutes");
    AddTranslation("en", "45 minutes",                  L"45 minutes");
    AddTranslation("fr", "45 minutes",                  L"45 minutes");
    AddTranslation("en", "60 minutes",                  L"60 minutes");
    AddTranslation("fr", "60 minutes",                  L"60 minutes");
    AddTranslation("en", "1 hour",                      L"1 hour");
    AddTranslation("fr", "1 hour",                      L"1 heure");
    AddTranslation("en", "1 track",                     L"1 track");
    AddTranslation("fr", "1 track",                     L"1 piste");
    AddTranslation("en", "5 tracks",                    L"5 tracks");
    AddTranslation("fr", "5 tracks",                    L"5 pistes");
    AddTranslation("en", "10 tracks",                   L"10 tracks");
    AddTranslation("fr", "10 tracks",                   L"10 pistes");

    // ============================================================
    // main.cpp
    // ============================================================
    AddTranslation("en", "Loaded Plugins",                          L"Audio formats");
    AddTranslation("fr", "Loaded Plugins",                          L"Formats audio");
    AddTranslation("en", "Could not open readme.txt. Make sure the docs folder is present alongside MediaAccess.exe.",
                         L"The readme could not be opened. Please reinstall MediaAccess.");
    AddTranslation("fr", "Could not open readme.txt. Make sure the docs folder is present alongside MediaAccess.exe.",
                         L"Le fichier d'aide n'a pas pu être ouvert. Veuillez réinstaller MediaAccess.");
    AddTranslation("en", "Readme",                                  L"Readme");
    AddTranslation("fr", "Readme",                                  L"Lisez-moi");
    AddTranslation("en", "Bookmark added",                          L"Bookmark added");
    AddTranslation("fr", "Bookmark added",                          L"Signet ajouté");

    // v1.60 — now-playing source label for local files
    AddTranslation("en", "(Local)",                                 L"(Local)");
    AddTranslation("fr", "(Local)",                                 L"(Local)");

    AddTranslation("en", "Shuffle on",                              L"Shuffle on");
    AddTranslation("fr", "Shuffle on",                              L"Aléatoire activé");
    AddTranslation("en", "Shuffle off",                             L"Shuffle off");
    AddTranslation("fr", "Shuffle off",                             L"Aléatoire désactivé");
    // Crossfade (F) — "fondu enchaîné", never bare "fondu" (the sleep timer fades too)
    AddTranslation("en", "Crossfade on",                            L"Crossfade on");
    AddTranslation("fr", "Crossfade on",                            L"Fondu enchaîné activé");
    AddTranslation("en", "Crossfade off",                           L"Crossfade off");
    AddTranslation("fr", "Crossfade off",                           L"Fondu enchaîné désactivé");
    // Volume analysis (playlist manager)
    AddTranslation("en", "Analysing the volume of %d tracks", L"Analysing the volume of %d tracks");
    AddTranslation("fr", "Analysing the volume of %d tracks", L"Analyse du volume de %d pistes");
    AddTranslation("en", "Analysing the volume of 1 track", L"Analysing the volume of 1 track");
    AddTranslation("fr", "Analysing the volume of 1 track", L"Analyse du volume d'une piste");
    AddTranslation("en", "Volume analysis: %d of %d", L"Volume analysis: %d of %d");
    AddTranslation("fr", "Volume analysis: %d of %d", L"Analyse du volume : %d sur %d");
    AddTranslation("en", "No volume analysis running", L"No volume analysis running");
    AddTranslation("fr", "No volume analysis running", L"Aucune analyse du volume en cours");
    AddTranslation("en", "%d tracks analysed", L"%d tracks analysed");
    AddTranslation("fr", "%d tracks analysed", L"%d pistes analysées");
    AddTranslation("en", "1 track analysed", L"1 track analysed");
    AddTranslation("fr", "1 track analysed", L"1 piste analysée");
    AddTranslation("en", "Volume analysis stopped, %d tracks analysed", L"Volume analysis stopped, %d tracks analysed");
    AddTranslation("fr", "Volume analysis stopped, %d tracks analysed", L"Analyse du volume arrêtée, %d pistes analysées");
    AddTranslation("en", "Volume analysis stopped, 1 track analysed", L"Volume analysis stopped, 1 track analysed");
    AddTranslation("fr", "Volume analysis stopped, 1 track analysed", L"Analyse du volume arrêtée, 1 piste analysée");
    AddTranslation("en", "No track to analyse", L"No track to analyse");
    AddTranslation("fr", "No track to analyse", L"Aucune piste à analyser");
    AddTranslation("en", "Analyse the volume of the tracks", L"Analyse the volume of the tracks");
    AddTranslation("fr", "Analyse the volume of the tracks", L"Analyser le volume des pistes");
    AddTranslation("en", "Stop the volume analysis", L"Stop the volume analysis");
    AddTranslation("fr", "Stop the volume analysis", L"Arrêter l'analyse du volume");
    AddTranslation("en", "Announce the progress of the volume analysis", L"Announce the progress of the volume analysis");
    AddTranslation("fr", "Announce the progress of the volume analysis", L"Annoncer la progression de l'analyse du volume");
    // Main window Applications menu: the toggle's name, as in its announcement
    AddTranslation("en", "Crossfade",                               L"Crossfade");
    AddTranslation("fr", "Crossfade",                               L"Fondu enchaîné");
    AddTranslation("en", "Shuffle",                                 L"Shuffle");
    AddTranslation("fr", "Shuffle",                                 L"Aléatoire");
    AddTranslation("en", "Position announcement on",                L"Position announcement on");
    AddTranslation("fr", "Position announcement on",                L"Annonce de position activée");
    AddTranslation("en", "Position announcement off",               L"Position announcement off");
    AddTranslation("fr", "Position announcement off",               L"Annonce de position désactivée");
    AddTranslation("en", "Subtitle speech on",                      L"Subtitle speech on");
    AddTranslation("fr", "Subtitle speech on",                      L"Énoncé des sous-titres activé");
    AddTranslation("en", "Subtitle speech off",                     L"Subtitle speech off");
    AddTranslation("fr", "Subtitle speech off",                     L"Énoncé des sous-titres désactivé");
    AddTranslation("en", "Select YouTube downloads folder",         L"Select YouTube downloads folder");
    AddTranslation("fr", "Select YouTube downloads folder",         L"Sélectionner le dossier de téléchargement YouTube");
    AddTranslation("en", "Failed to register window class.",        L"Failed to register window class.");
    AddTranslation("fr", "Failed to register window class.",        L"Échec de l'enregistrement de la classe de fenêtre.");
    AddTranslation("en", "Failed to create window.",                L"Failed to create window.");
    AddTranslation("fr", "Failed to create window.",                L"Échec de la création de la fenêtre.");

    // ============================================================
    // Language combo entries
    // ============================================================
    AddTranslation("en", "Language",                                L"Language");
    AddTranslation("fr", "Language",                                L"Langue");

    // ============================================================
    // "Test YouTube playback" diagnostic dialog (new in v1.0.7)
    // ============================================================
    AddTranslation("en", "Test YouTube playback", L"Test YouTube playback");
    AddTranslation("fr", "Test YouTube playback", L"Tester la lecture YouTube");

    AddTranslation("en",
        "yt-dlp not found.\n\nMediaAccess looks for it in:\n  - %LOCALAPPDATA%\\MediaAccess\\yt-dlp.exe\n  - <install>\\lib\\yt-dlp.exe\n  - system PATH",
        L"yt-dlp not found.\n\nMediaAccess looks for it in:\n  - %LOCALAPPDATA%\\MediaAccess\\yt-dlp.exe\n  - <install>\\lib\\yt-dlp.exe\n  - system PATH");
    AddTranslation("fr",
        "yt-dlp not found.\n\nMediaAccess looks for it in:\n  - %LOCALAPPDATA%\\MediaAccess\\yt-dlp.exe\n  - <install>\\lib\\yt-dlp.exe\n  - system PATH",
        L"yt-dlp introuvable.\n\nMediaAccess le cherche dans :\n  - %LOCALAPPDATA%\\MediaAccess\\yt-dlp.exe\n  - <installation>\\lib\\yt-dlp.exe\n  - le PATH système");

    AddTranslation("en", "Version: ", L"Version: ");
    AddTranslation("fr", "Version: ", L"Version : ");

    AddTranslation("en", "available", L"available");
    AddTranslation("fr", "available", L"disponible");

    AddTranslation("en", "not available", L"not available");
    AddTranslation("fr", "not available", L"non disponible");

    AddTranslation("en", "If a YouTube video still fails, check the log file at:\n",
                         L"If a YouTube video still fails, check the log file at:\n");
    AddTranslation("fr", "If a YouTube video still fails, check the log file at:\n",
                         L"Si une vidéo YouTube échoue encore, consultez le fichier journal :\n");

    // v1.72 — Keymap combo handlers (actions_window.cpp). Single-word atoms
    // ("Keymap", "active", "imported"...) are composed at runtime into the
    // spoken announcements ("Keymap USA active, 287 shortcuts").
    AddTranslation("en", "Could not import keymap", L"Could not import keymap");
    AddTranslation("fr", "Could not import keymap", L"Impossible d'importer le keymap");

    AddTranslation("en", "Could not export keymap", L"Could not export keymap");
    AddTranslation("fr", "Could not export keymap", L"Impossible d'exporter le keymap");

    // issue #12 — bare-key guard for YouTube download shortcuts.
    // v2.76 — Playlist manager action category
    AddTranslation("en", "not measured", L"not measured");
    AddTranslation("fr", "not measured", L"non mesurées");
    AddTranslation("en", "Playlist manager shortcuts must be Ctrl or Ctrl+Shift with a letter or a digit, or a function key (except F2 and F10). Ctrl+S, Ctrl+A and Ctrl+V are already used in that window.", L"Playlist manager shortcuts must be Ctrl or Ctrl+Shift with a letter or a digit, or a function key (except F2 and F10). Ctrl+S, Ctrl+A and Ctrl+V are already used in that window.");
    AddTranslation("fr", "Playlist manager shortcuts must be Ctrl or Ctrl+Shift with a letter or a digit, or a function key (except F2 and F10). Ctrl+S, Ctrl+A and Ctrl+V are already used in that window.", L"Les raccourcis du gestionnaire de listes de lecture doivent être Ctrl ou Ctrl+Maj avec une lettre ou un chiffre, ou une touche de fonction (sauf F2 et F10). Ctrl+S, Ctrl+A et Ctrl+V sont déjà utilisés dans cette fenêtre.");
    AddTranslation("en", "This shortcut is already a global shortcut and would never reach the playlist manager:", L"This shortcut is already a global shortcut and would never reach the playlist manager:");
    AddTranslation("fr", "This shortcut is already a global shortcut and would never reach the playlist manager:", L"Ce raccourci est déjà un raccourci global et n'atteindrait jamais le gestionnaire de listes de lecture :");
    AddTranslation("en", "Invalid shortcut", L"Invalid shortcut");
    AddTranslation("fr", "Invalid shortcut", L"Raccourci invalide");

    AddTranslation("en",
        "YouTube download shortcuts must include a modifier key (Ctrl, "
        "Shift, Alt, or Windows). A key on its own would clash with the "
        "results list navigation.",
        L"YouTube download shortcuts must include a modifier key (Ctrl, "
        L"Shift, Alt, or Windows). A key on its own would clash with the "
        L"results list navigation.");
    AddTranslation("fr",
        "YouTube download shortcuts must include a modifier key (Ctrl, "
        "Shift, Alt, or Windows). A key on its own would clash with the "
        "results list navigation.",
        L"Les raccourcis de téléchargement YouTube doivent inclure une touche "
        L"de modification (Ctrl, Maj, Alt ou Windows). Une touche seule "
        L"entrerait en conflit avec la navigation dans la liste des résultats.");

    AddTranslation("en", "Could not delete keymap", L"Could not delete keymap");
    AddTranslation("fr", "Could not delete keymap", L"Impossible de supprimer le keymap");

    AddTranslation("en", "Cannot delete the active keymap.",
                         L"Cannot delete the active keymap.");
    AddTranslation("fr", "Cannot delete the active keymap.",
                         L"Impossible de supprimer le keymap actif.");

    AddTranslation("en", "Delete keymap", L"Delete keymap");
    AddTranslation("fr", "Delete keymap", L"Supprimer le keymap");

    AddTranslation("en", "Invalid keymap name.", L"Invalid keymap name.");
    AddTranslation("fr", "Invalid keymap name.", L"Nom de keymap invalide.");

    AddTranslation("en", "A keymap with that name already exists.",
                         L"A keymap with that name already exists.");
    AddTranslation("fr", "A keymap with that name already exists.",
                         L"Un keymap avec ce nom existe déjà.");

    AddTranslation("en", "Keymap",    L"Keymap");
    AddTranslation("fr", "Keymap",    L"Keymap");
    AddTranslation("en", "active",    L"active");
    AddTranslation("fr", "active",    L"activé");
    AddTranslation("en", "imported",  L"imported");
    AddTranslation("fr", "imported",  L"importé");
    AddTranslation("en", "exported",  L"exported");
    AddTranslation("fr", "exported",  L"exporté");
    AddTranslation("en", "deleted",   L"deleted");
    AddTranslation("fr", "deleted",   L"supprimé");
    AddTranslation("en", "created",   L"created");
    AddTranslation("fr", "created",   L"créé");
    AddTranslation("en", "shortcuts", L"shortcuts");
    AddTranslation("fr", "shortcuts", L"raccourcis");

    // v2.78 — Extract audio CD window (ui_cd_rip.cpp)
    AddTranslation("en", "drive %lc",   L"drive %lc");
    AddTranslation("fr", "drive %lc",   L"lecteur %lc");
    AddTranslation("en", "1 track",     L"1 track");
    AddTranslation("fr", "1 track",     L"1 piste");
    AddTranslation("en", "%d tracks",   L"%d tracks");
    AddTranslation("fr", "%d tracks",   L"%d pistes");
    AddTranslation("en", "%d minute",   L"%d minute");
    AddTranslation("fr", "%d minute",   L"%d minute");
    AddTranslation("en", "%d minutes",  L"%d minutes");
    AddTranslation("fr", "%d minutes",  L"%d minutes");
    AddTranslation("en", "no disc",     L"no disc");
    AddTranslation("fr", "no disc",     L"aucun disque");
    AddTranslation("en", "no audio CD", L"no audio CD");
    AddTranslation("fr", "no audio CD", L"pas de CD audio");
    AddTranslation("en", "Track %d",    L"Track %d");
    AddTranslation("fr", "Track %d",    L"Piste %d");
    AddTranslation("en", "Title",       L"Title");
    AddTranslation("fr", "Title",       L"Titre");
    AddTranslation("en", "Duration",    L"Duration");
    AddTranslation("fr", "Duration",    L"Durée");
    AddTranslation("en", "Tray open",   L"Tray open");
    AddTranslation("fr", "Tray open",   L"Tiroir ouvert");
    AddTranslation("en", "Tray closed", L"Tray closed");
    AddTranslation("fr", "Tray closed", L"Tiroir fermé");
    AddTranslation("en", "Extract audio CD: %ls", L"Extract audio CD: %ls");
    AddTranslation("fr", "Extract audio CD: %ls", L"Extraire un CD audio : %ls");
    AddTranslation("en", "Close the tray by hand", L"Close the tray by hand");
    AddTranslation("fr", "Close the tray by hand", L"Refermez le tiroir à la main");
    AddTranslation("en", "The tray cannot be opened", L"The tray cannot be opened");
    AddTranslation("fr", "The tray cannot be opened", L"Le tiroir ne peut pas être ouvert");
    AddTranslation("en", "CD inserted in %ls", L"CD inserted in %ls");
    AddTranslation("fr", "CD inserted in %ls", L"CD inséré dans le %ls");
    AddTranslation("en", "No audio CD in %ls", L"No audio CD in %ls");
    AddTranslation("fr", "No audio CD in %ls", L"Pas de CD audio dans le %ls");
    // v2.78 — extraction (phase 2)
    AddTranslation("en", "WAV (uncompressed)", L"WAV (uncompressed)");
    AddTranslation("fr", "WAV (uncompressed)", L"WAV (non compressé)");
    AddTranslation("en", "FLAC (lossless)", L"FLAC (lossless)");
    AddTranslation("fr", "FLAC (lossless)", L"FLAC (sans perte)");
    AddTranslation("en", "Choose the output folder", L"Choose the output folder");
    AddTranslation("fr", "Choose the output folder", L"Choisir le dossier de sortie");
    AddTranslation("en", "Audio CD %04d-%02d-%02d %02dh%02d", L"Audio CD %04d-%02d-%02d %02dh%02d");
    AddTranslation("fr", "Audio CD %04d-%02d-%02d %02dh%02d", L"CD audio %04d-%02d-%02d %02dh%02d");
    AddTranslation("en", "An extraction is already running", L"An extraction is already running");
    AddTranslation("fr", "An extraction is already running", L"Une extraction est déjà en cours");
    AddTranslation("en", "An extraction is running. Stop it first.", L"An extraction is running. Stop it first.");
    AddTranslation("fr", "An extraction is running. Stop it first.", L"Une extraction est en cours. Arrêtez-la d'abord.");
    AddTranslation("en", "No extraction is running", L"No extraction is running");
    AddTranslation("fr", "No extraction is running", L"Aucune extraction en cours");
    AddTranslation("en", "No audio CD in the drive", L"No audio CD in the drive");
    AddTranslation("fr", "No audio CD in the drive", L"Pas de CD audio dans le lecteur");
    AddTranslation("en", "No track is ticked", L"No track is ticked");
    AddTranslation("fr", "No track is ticked", L"Aucune piste cochée");
    AddTranslation("en", "Extracting to %ls", L"Extracting to %ls");
    AddTranslation("fr", "Extracting to %ls", L"Extraction vers %ls");
    AddTranslation("en", "Track %d of %d: %ls", L"Track %d of %d: %ls");
    AddTranslation("fr", "Track %d of %d: %ls", L"Piste %d sur %d : %ls");
    AddTranslation("en", "Track %d of %d, %d %%, total %d %%", L"Track %d of %d, %d %%, total %d %%");
    AddTranslation("fr", "Track %d of %d, %d %%, total %d %%", L"Piste %d sur %d, %d %%, total %d %%");
    AddTranslation("en", "less than a minute left", L"less than a minute left");
    AddTranslation("fr", "less than a minute left", L"moins d'une minute restante");
    AddTranslation("en", "about %d minutes left", L"about %d minutes left");
    AddTranslation("fr", "about %d minutes left", L"environ %d minutes restantes");
    AddTranslation("en", "Extraction done: 1 track", L"Extraction done: 1 track");
    AddTranslation("fr", "Extraction done: 1 track", L"Extraction terminée : 1 piste");
    AddTranslation("en", "Extraction done: %d tracks", L"Extraction done: %d tracks");
    AddTranslation("fr", "Extraction done: %d tracks", L"Extraction terminée : %d pistes");
    AddTranslation("en", "Extraction stopped, no track written", L"Extraction stopped, no track written");
    AddTranslation("fr", "Extraction stopped, no track written", L"Extraction arrêtée, aucune piste écrite");
    AddTranslation("en", "Extraction stopped, %d tracks written", L"Extraction stopped, %d tracks written");
    AddTranslation("fr", "Extraction stopped, %d tracks written", L"Extraction arrêtée, %d pistes écrites");
    AddTranslation("en", "Extract / Stop", L"Extract / Stop");
    AddTranslation("fr", "Extract / Stop", L"Extraire / Arrêter");
    AddTranslation("en", "Announce the progress", L"Announce the progress");
    AddTranslation("fr", "Announce the progress", L"Annoncer la progression");
    AddTranslation("en", "Track %d cannot be read. Check that the disc is in the drive.",
                         L"Track %d cannot be read. Check that the disc is in the drive.");
    AddTranslation("fr", "Track %d cannot be read. Check that the disc is in the drive.",
                         L"La piste %d ne peut pas être lue. Vérifiez que le disque est dans le lecteur.");
    AddTranslation("en", "Reading track %d failed. The disc may have been removed.",
                         L"Reading track %d failed. The disc may have been removed.");
    AddTranslation("fr", "Reading track %d failed. The disc may have been removed.",
                         L"La lecture de la piste %d a échoué. Le disque a peut-être été retiré.");
    AddTranslation("en", "Cannot write to the folder %ls. Choose another folder.",
                         L"Cannot write to the folder %ls. Choose another folder.");
    AddTranslation("fr", "Cannot write to the folder %ls. Choose another folder.",
                         L"Impossible d'écrire dans le dossier %ls. Choisissez un autre dossier.");
    // v2.81 — paths too long for Windows, and a clearer cause when a folder fails
    AddTranslation("en", "The folder %ls is too long for Windows. Choose a shorter folder.",
                         L"The folder %ls is too long for Windows. Choose a shorter folder.");
    AddTranslation("fr", "The folder %ls is too long for Windows. Choose a shorter folder.",
                         L"Le dossier %ls est trop long pour Windows. Choisissez un dossier plus court.");
    AddTranslation("en", "The path of %d tracks is too long for Windows: %d characters, %d at most.",
                         L"The path of %d tracks is too long for Windows: %d characters, %d at most.");
    AddTranslation("fr", "The path of %d tracks is too long for Windows: %d characters, %d at most.",
                         L"Le chemin de %d pistes est trop long pour Windows : %d caractères, %d au plus.");
    AddTranslation("en", "The album folder is too long for Windows: %d characters, %d at most.",
                         L"The album folder is too long for Windows: %d characters, %d at most.");
    AddTranslation("fr", "The album folder is too long for Windows: %d characters, %d at most.",
                         L"Le dossier de l'album est trop long pour Windows : %d caractères, %d au plus.");
    AddTranslation("en", "MediaAccess can shorten the names, or you can choose a shorter folder or name template.",
                         L"MediaAccess can shorten the names, or you can choose a shorter folder or name template.");
    AddTranslation("fr", "MediaAccess can shorten the names, or you can choose a shorter folder or name template.",
                         L"MediaAccess peut raccourcir les noms, ou vous pouvez choisir un dossier ou un modèle de nom plus court.");
    AddTranslation("en", "&Shorten the names", L"&Shorten the names");
    AddTranslation("fr", "&Shorten the names", L"&Raccourcir les noms");
    AddTranslation("en", "&Change the folder or the names", L"&Change the folder or the names");
    AddTranslation("fr", "&Change the folder or the names", L"&Changer le dossier ou les noms");
    AddTranslation("en", "Windows refuses to write in %ls. Choose another folder.",
                         L"Windows refuses to write in %ls. Choose another folder.");
    AddTranslation("fr", "Windows refuses to write in %ls. Choose another folder.",
                         L"Windows refuse d'écrire dans %ls. Choisissez un autre dossier.");
    AddTranslation("en", "Cannot create the folder %ls. Choose another folder.",
                         L"Cannot create the folder %ls. Choose another folder.");
    AddTranslation("fr", "Cannot create the folder %ls. Choose another folder.",
                         L"Impossible de créer le dossier %ls. Choisissez un autre dossier.");
    AddTranslation("en", "Writing to %ls failed. The disk may be full.",
                         L"Writing to %ls failed. The disk may be full.");
    AddTranslation("fr", "Writing to %ls failed. The disk may be full.",
                         L"L'écriture dans %ls a échoué. Le disque est peut-être plein.");
    AddTranslation("en", "An audio CD extraction is running. Stop it and quit?",
                         L"An audio CD extraction is running. Stop it and quit?");
    AddTranslation("fr", "An audio CD extraction is running. Stop it and quit?",
                         L"Une extraction de CD audio est en cours. L'arrêter et quitter ?");
    AddTranslation("en", "Audio CD extraction shortcuts must be Ctrl or Ctrl+Shift with a letter "
                         "or a digit, or a function key (except F2 and F10). Ctrl+S, Ctrl+A "
                         "and Ctrl+V are not allowed.",
                         L"Audio CD extraction shortcuts must be Ctrl or Ctrl+Shift with a letter "
                         L"or a digit, or a function key (except F2 and F10). Ctrl+S, Ctrl+A "
                         L"and Ctrl+V are not allowed.");
    AddTranslation("fr", "Audio CD extraction shortcuts must be Ctrl or Ctrl+Shift with a letter "
                         "or a digit, or a function key (except F2 and F10). Ctrl+S, Ctrl+A "
                         "and Ctrl+V are not allowed.",
                         L"Les raccourcis de l'extraction de CD audio doivent être Ctrl ou Ctrl+Maj avec une lettre "
                         L"ou un chiffre, ou une touche de fonction (sauf F2 et F10). Ctrl+S, Ctrl+A "
                         L"et Ctrl+V ne sont pas permis.");
    AddTranslation("en", "This shortcut is already a global shortcut and would never reach the audio CD extraction window:",
                         L"This shortcut is already a global shortcut and would never reach the audio CD extraction window:");
    AddTranslation("fr", "This shortcut is already a global shortcut and would never reach the audio CD extraction window:",
                         L"Ce raccourci est déjà un raccourci global et n'atteindrait jamais la fenêtre d'extraction de CD audio :");
    // v2.78 — names of the disc (phase 3)
    AddTranslation("en", "Looking up the disc...", L"Looking up the disc...");
    AddTranslation("fr", "Looking up the disc...", L"Recherche des informations du disque...");
    AddTranslation("en", "Unknown disc. The tracks are named Track 1, Track 2. You can change them.",
                         L"Unknown disc. The tracks are named Track 1, Track 2. You can change them.");
    AddTranslation("fr", "Unknown disc. The tracks are named Track 1, Track 2. You can change them.",
                         L"Disque inconnu. Les pistes sont nommées Piste 1, Piste 2. Vous pouvez les modifier.");
    AddTranslation("en", "Found in MediaAccess's memory: %ls", L"Found in MediaAccess's memory: %ls");
    AddTranslation("fr", "Found in MediaAccess's memory: %ls", L"Retrouvé dans la mémoire de MediaAccess : %ls");
    AddTranslation("en", "Found in the CD-Text: %ls", L"Found in the CD-Text: %ls");
    AddTranslation("fr", "Found in the CD-Text: %ls", L"Trouvé dans le CD-Text : %ls");
    AddTranslation("en", "Found on GnuDB: %ls", L"Found on GnuDB: %ls");
    AddTranslation("fr", "Found on GnuDB: %ls", L"Trouvé sur GnuDB : %ls");
    AddTranslation("en", "Found on MusicBrainz: %ls", L"Found on MusicBrainz: %ls");
    AddTranslation("fr", "Found on MusicBrainz: %ls", L"Trouvé sur MusicBrainz : %ls");
    AddTranslation("en", "%d editions, the first one is chosen, %ls to change",
                         L"%d editions, the first one is chosen, %ls to change");
    AddTranslation("fr", "%d editions, the first one is chosen, %ls to change",
                         L"%d éditions, la première est choisie, %ls pour changer");
    AddTranslation("en", "Names found, your changes are kept. %ls to use them",
                         L"Names found, your changes are kept. %ls to use them");
    AddTranslation("fr", "Names found, your changes are kept. %ls to use them",
                         L"Noms trouvés, vos modifications sont gardées. %ls pour les utiliser");
    AddTranslation("en", "No edition found for this disc", L"No edition found for this disc");
    AddTranslation("fr", "No edition found for this disc", L"Aucune édition trouvée pour ce disque");
    AddTranslation("en", "%d of these files already exist in %ls. Replace them?",
                         L"%d of these files already exist in %ls. Replace them?");
    AddTranslation("fr", "%d of these files already exist in %ls. Replace them?",
                         L"%d de ces fichiers existent déjà dans %ls. Les remplacer ?");
    AddTranslation("en", "Look the disc up again", L"Look the disc up again");
    AddTranslation("fr", "Look the disc up again", L"Chercher de nouveau le disque");
    AddTranslation("en", "Choose another edition", L"Choose another edition");
    AddTranslation("fr", "Choose another edition", L"Choisir une autre édition");
    AddTranslation("en", "CD %d of %d", L"CD %d of %d");
    AddTranslation("fr", "CD %d of %d", L"CD %d sur %d");
    AddTranslation("en", "%albumartist%, %artist%, %album%, %year%, %track%, %tracktotal%, %title%, %disc%, %disctotal%, %genre%, %label%. A backslash makes a sub-folder.",
                         L"%albumartist%, %artist%, %album%, %year%, %track%, %tracktotal%, %title%, %disc%, %disctotal%, %genre%, %label%. A backslash makes a sub-folder.");
    AddTranslation("fr", "%albumartist%, %artist%, %album%, %year%, %track%, %tracktotal%, %title%, %disc%, %disctotal%, %genre%, %label%. A backslash makes a sub-folder.",
                         L"%albumartist% (artiste de l'album), %artist% (artiste de la piste), %album%, %year% (année), %track% (piste), %tracktotal% (nombre de pistes), %title% (titre), %disc% (disque), %disctotal% (nombre de disques), %genre%, %label% (étiquette). Une barre oblique inverse fait un sous-dossier.");
    // v2.78 — extraction formats and qualities (phase 4)
    AddTranslation("en", "Album", L"Album");
    AddTranslation("fr", "Album", L"Album");
    AddTranslation("en", "Artist", L"Artist");
    AddTranslation("fr", "Artist", L"Artiste");
    AddTranslation("en", "Level 5 (default)", L"Level 5 (default)");
    AddTranslation("fr", "Level 5 (default)", L"Niveau 5 (par défaut)");
    AddTranslation("en", "Level 8 (smallest, slowest)", L"Level 8 (smallest, slowest)");
    AddTranslation("fr", "Level 8 (smallest, slowest)", L"Niveau 8 (le plus petit, le plus lent)");
    AddTranslation("en", "Level 0 (fastest)", L"Level 0 (fastest)");
    AddTranslation("fr", "Level 0 (fastest)", L"Niveau 0 (le plus rapide)");
    AddTranslation("en", "VBR V0, about 245 kbps (default)", L"VBR V0, about 245 kbps (default)");
    AddTranslation("fr", "VBR V0, about 245 kbps (default)", L"VBR V0, environ 245 kbps (par défaut)");
    AddTranslation("en", "VBR V2, about 190 kbps", L"VBR V2, about 190 kbps");
    AddTranslation("fr", "VBR V2, about 190 kbps", L"VBR V2, environ 190 kbps");
    AddTranslation("en", "VBR V4, about 165 kbps", L"VBR V4, about 165 kbps");
    AddTranslation("fr", "VBR V4, about 165 kbps", L"VBR V4, environ 165 kbps");
    AddTranslation("en", "CBR 320 kbps", L"CBR 320 kbps");
    AddTranslation("fr", "CBR 320 kbps", L"CBR 320 kbps");
    AddTranslation("en", "CBR 256 kbps", L"CBR 256 kbps");
    AddTranslation("fr", "CBR 256 kbps", L"CBR 256 kbps");
    AddTranslation("en", "CBR 192 kbps", L"CBR 192 kbps");
    AddTranslation("fr", "CBR 192 kbps", L"CBR 192 kbps");
    AddTranslation("en", "CBR 128 kbps", L"CBR 128 kbps");
    AddTranslation("fr", "CBR 128 kbps", L"CBR 128 kbps");
    AddTranslation("en", "Quality 6, about 192 kbps (default)", L"Quality 6, about 192 kbps (default)");
    AddTranslation("fr", "Quality 6, about 192 kbps (default)", L"Qualité 6, environ 192 kbps (par défaut)");
    AddTranslation("en", "Quality 8, about 256 kbps", L"Quality 8, about 256 kbps");
    AddTranslation("fr", "Quality 8, about 256 kbps", L"Qualité 8, environ 256 kbps");
    AddTranslation("en", "Quality 10, about 500 kbps", L"Quality 10, about 500 kbps");
    AddTranslation("fr", "Quality 10, about 500 kbps", L"Qualité 10, environ 500 kbps");
    AddTranslation("en", "Quality 5, about 160 kbps", L"Quality 5, about 160 kbps");
    AddTranslation("fr", "Quality 5, about 160 kbps", L"Qualité 5, environ 160 kbps");
    AddTranslation("en", "Quality 4, about 128 kbps", L"Quality 4, about 128 kbps");
    AddTranslation("fr", "Quality 4, about 128 kbps", L"Qualité 4, environ 128 kbps");
    AddTranslation("en", "160 kbps (default)", L"160 kbps (default)");
    AddTranslation("fr", "160 kbps (default)", L"160 kbps (par défaut)");
    AddTranslation("en", "192 kbps", L"192 kbps");
    AddTranslation("fr", "192 kbps", L"192 kbps");
    AddTranslation("en", "256 kbps", L"256 kbps");
    AddTranslation("fr", "256 kbps", L"256 kbps");
    AddTranslation("en", "128 kbps", L"128 kbps");
    AddTranslation("fr", "128 kbps", L"128 kbps");
    AddTranslation("en", "96 kbps", L"96 kbps");
    AddTranslation("fr", "96 kbps", L"96 kbps");
    AddTranslation("en", "16-bit, 44.1 kHz (as on the CD)", L"16-bit, 44.1 kHz (as on the CD)");
    AddTranslation("fr", "16-bit, 44.1 kHz (as on the CD)", L"16 bits, 44,1 kHz (comme sur le CD)");
    // v2.78 — Secure mode, AccurateRip, offset, log (phase 5)
    AddTranslation("en", "Fast (one read, checked with AccurateRip)", L"Fast (one read, checked with AccurateRip)");
    AddTranslation("fr", "Fast (one read, checked with AccurateRip)", L"Rapide (une lecture, vérifiée avec AccurateRip)");
    AddTranslation("en", "Secure (two reads compared, slower)", L"Secure (two reads compared, slower)");
    AddTranslation("fr", "Secure (two reads compared, slower)", L"Sécurisé (deux lectures comparées, plus lent)");
    AddTranslation("en", "Detecting the read offset, about two minutes. You can keep working.", L"Detecting the read offset, about two minutes. You can keep working.");
    AddTranslation("fr", "Detecting the read offset, about two minutes. You can keep working.", L"Détection du décalage de lecture, environ deux minutes. Vous pouvez continuer à travailler.");
    AddTranslation("en", "Read offset detected: %+d samples, confirmed on two tracks", L"Read offset detected: %+d samples, confirmed on two tracks");
    AddTranslation("fr", "Read offset detected: %+d samples, confirmed on two tracks", L"Décalage de lecture détecté : %+d échantillons, confirmé sur deux pistes");
    AddTranslation("en", "This disc is not in AccurateRip: the offset cannot be detected with it. Try another CD.", L"This disc is not in AccurateRip: the offset cannot be detected with it. Try another CD.");
    AddTranslation("fr", "This disc is not in AccurateRip: the offset cannot be detected with it. Try another CD.", L"Ce disque n'est pas dans AccurateRip : il ne permet pas de détecter le décalage. Essayez un autre CD.");
    AddTranslation("en", "This disc has too few tracks to detect the offset. Try another CD.", L"This disc has too few tracks to detect the offset. Try another CD.");
    AddTranslation("fr", "This disc has too few tracks to detect the offset. Try another CD.", L"Ce disque a trop peu de pistes pour détecter le décalage. Essayez un autre CD.");
    AddTranslation("en", "No offset matches AccurateRip on this disc. Try another CD.", L"No offset matches AccurateRip on this disc. Try another CD.");
    AddTranslation("fr", "No offset matches AccurateRip on this disc. Try another CD.", L"Aucun décalage ne concorde avec AccurateRip sur ce disque. Essayez un autre CD.");
    AddTranslation("en", "The offset could not be detected: the disc could not be read.", L"The offset could not be detected: the disc could not be read.");
    AddTranslation("fr", "The offset could not be detected: the disc could not be read.", L"Le décalage n'a pas pu être détecté : le disque n'a pas pu être lu.");
    AddTranslation("en", "The read offset is being detected. Wait for the end.", L"The read offset is being detected. Wait for the end.");
    AddTranslation("fr", "The read offset is being detected. Wait for the end.", L"Le décalage de lecture est en cours de détection. Attendez la fin.");
    AddTranslation("en", "No track to extract again", L"No track to extract again");
    AddTranslation("fr", "No track to extract again", L"Aucune piste à réextraire");
    AddTranslation("en", "No log yet", L"No log yet");
    AddTranslation("fr", "No log yet", L"Pas encore de journal");
    AddTranslation("en", "No extraction yet", L"No extraction yet");
    AddTranslation("fr", "No extraction yet", L"Pas encore d'extraction");
    AddTranslation("en", "accurate", L"accurate");
    AddTranslation("fr", "accurate", L"exacte");
    AddTranslation("en", "all accurate", L"all accurate");
    AddTranslation("fr", "all accurate", L"toutes exactes");
    AddTranslation("en", "%d accurate, %d not confirmed", L"%d accurate, %d not confirmed");
    AddTranslation("fr", "%d accurate, %d not confirmed", L"%d exactes, %d non confirmées");
    AddTranslation("en", "%ls to extract them again in Secure mode", L"%ls to extract them again in Secure mode");
    AddTranslation("fr", "%ls to extract them again in Secure mode", L"%ls pour les réextraire en mode sécurisé");
    AddTranslation("en", "disc not in AccurateRip", L"disc not in AccurateRip");
    AddTranslation("fr", "disc not in AccurateRip", L"disque absent d'AccurateRip");
    AddTranslation("en", "not verified", L"not verified");
    AddTranslation("fr", "not verified", L"non vérifiée");
    AddTranslation("en", "Warning: track %d, %d suspicious blocks", L"Warning: track %d, %d suspicious blocks");
    AddTranslation("fr", "Warning: track %d, %d suspicious blocks", L"Attention : piste %d, %d blocs suspects");
    AddTranslation("en", "Extract again the tracks not confirmed, in Secure mode", L"Extract again the tracks not confirmed, in Secure mode");
    AddTranslation("fr", "Extract again the tracks not confirmed, in Secure mode", L"Réextraire en mode sécurisé les pistes non confirmées");
    AddTranslation("en", "Open the log of the last extraction", L"Open the log of the last extraction");
    AddTranslation("fr", "Open the log of the last extraction", L"Ouvrir le journal de la dernière extraction");
    AddTranslation("en", "Open the folder of the last extraction", L"Open the folder of the last extraction");
    AddTranslation("fr", "Open the folder of the last extraction", L"Ouvrir le dossier de la dernière extraction");
    AddTranslation("en", "Disc removed", L"Disc removed");
    AddTranslation("fr", "Disc removed", L"Disque retiré");
    AddTranslation("en", "Audio CD support is missing (basscd.dll). Please reinstall MediaAccess.",
                         L"Audio CD support is missing (basscd.dll). Please reinstall MediaAccess.");
    AddTranslation("fr", "Audio CD support is missing (basscd.dll). Please reinstall MediaAccess.",
                         L"La prise en charge des CD audio est absente (basscd.dll). Réinstallez MediaAccess.");
    AddTranslation("en", "No CD or DVD drive was found on this computer.",
                         L"No CD or DVD drive was found on this computer.");
    AddTranslation("fr", "No CD or DVD drive was found on this computer.",
                         L"Aucun lecteur de CD ou de DVD n'a été trouvé sur cet ordinateur.");
}

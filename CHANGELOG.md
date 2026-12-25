# SmallTone - historique des modifications

## 2.3.0 (25 déc. 2026)
- Nouveau voicing au choix (clic droit > Settings) : Reissue (par défaut, son inchangé) ou Vintage, plus serré et plus discret ; il est enregistré dans les presets utilisateur.
- Synchro tempo : pendant la lecture, le chorus se cale sur la position du morceau (chaque cycle démarre sur le temps), sans saut de son.
- Pédale d'expression sur Rate : la course réelle de la pédale est apprise toute seule, 0 et 100 % sont atteints même si la pédale ne va pas jusqu'au bout.
- Ligne d'état : elle remplace tout de suite le nom du preset pendant un réglage (plus de fondu entre les deux textes).
- Noms des réglages et des menus avec une majuscule à chaque mot (Rate Tempo Sync, Plugin Size, Glow Intensity…).
- Compilation locale : scripts build_windows.bat et build_macos.sh (résultat dans dist), JUCE téléchargé sans git.

## 2.2.2 (20 déc. 2026)
- Nom de fabricant « Nine Hands DSP » au lieu de « NINE HANDS | DSP » : REAPER range désormais le plugin dans le dossier « Nine Hands DSP » (il coupait l'ancien nom au « | » et affichait « NINE HANDS »). Les projets existants retrouvent le plugin normalement.

## 2.2.1 (30 nov. 2026)
- Clic droit dans les champs de texte : meme menu que les autres clics droits du plugin, meme taille de fenetre et de police (avant : menu JUCE agrandi par le zoom de l'interface ou sans le design du plugin).
- Taille de la fenetre : a chaque ouverture d'un projet, d'une chaine ou d'un preset, la fenetre s'ouvre a la taille par defaut choisie (clic droit > Plugin size > Default size). Une taille choisie pour une seule fenetre reste valable jusqu'a la fermeture de REAPER.


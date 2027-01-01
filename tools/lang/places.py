"""Où s'affiche un texte : ce que reçoit chaque fonction d'interface, argument par argument.
   'text' : un texte (tr) ; 'label' : un libellé qui sert d'identité (trLabel) ; 'keys' : un raccourci (trKeys)."""

LABELS = """Button SmallButton MenuItem BeginMenu Checkbox CheckboxFlags Selectable Combo BeginCombo SliderFloat SliderFloat2
SliderFloat3 SliderInt SliderAngle VSliderFloat DragFloat DragFloat2 DragFloat3 DragInt DragFloatRange2 InputText InputFloat InputInt
InputFloat2 InputFloat3 InputTextMultiline ColorEdit3 ColorEdit4 ColorPicker3 ColorPicker4 ColorButton CollapsingHeader RadioButton
Begin BeginPopupModal TreeNode TreeNodeEx BeginTabItem TableSetupColumn ListBox BeginListBox PlotLines InputTextWithHint""".split()
TEXTS = """Text TextDisabled TextWrapped TextUnformatted BulletText SetTooltip SetItemTooltip SeparatorText TextLinkOpenURL""".split()

PLACES = {('ImGui::' + n, 0): 'label' for n in LABELS} | {('ImGui::' + n, 0): 'text' for n in TEXTS}
PLACES |= {
    ('ImGui::TextColored', 1): 'text', ('ImGui::MenuItem', 1): 'keys', ('ImGui::InputTextWithHint', 1): 'text',
    ('ImGui::ProgressBar', 2): 'text', ('ImGui::BeginCombo', 1): 'text',
    ('RichTooltip', 0): 'text', ('RichTooltip', 1): 'keys',
}
# Un texte passé à « %s » par une fonction qui affiche : le mot est traduit là où il est écrit.
PASSED = {'ImGui::Text', 'ImGui::TextDisabled', 'ImGui::TextWrapped', 'ImGui::BulletText', 'ImGui::SetTooltip', 'ImGui::SetItemTooltip',
          'ImGui::TextColored'}

# Fonctions propres à un fichier qui traduisent elles-mêmes ce qu'elles reçoivent : (fichier, fonction, rang ; None : tous).
SHOWN = {
    ('StudioApp.cpp', 'add', 0), ('StudioApp.cpp', 'add', 1),
    ('NodeCommands.cpp', 'titleOf', 0), ('NodeCommands.cpp', 'titleOf', 1),
    ('StudioDialogs.cpp', 'row', 1), ('StudioDialogs.cpp', 'part', 0),
    ('StudioApp.cpp', 'mark', 1), ('StudioApp.cpp', 'Meter::instance().mark', 1), ('StudioApp.cpp', 'panel', 0),
    ('StudioEngine.cpp', 'mark', 1), ('HdrChain.cpp', 'mark', 1), ('StageLight.cpp', 'mark', 1), ('Meter.cpp', 'open', 1),
}
# De même pour les raccourcis.
SHOWN_KEYS = {('StudioDialogs.cpp', 'row', 0)}
# Fichiers dont les textes ne sont pas pour l'utilisateur : essais, commandes de la console.
NOT_SHOWN = {'StudioTests.cpp', 'TestHooks.cpp', 'Debugger.cpp', 'Autotest.cpp', 'ShowConsole.cpp', 'NetworkConsole.cpp', 'Language.h', 'Language.cpp'}
# Ce qui se dit pareil dans toutes les langues.
OWN = {'ms', '720p', '1080p', '4K', 'BBFx', 'x2', 'OK', 'GitHub', 'URL', 'MIDI', 'OSC', 'DMX', 'BPM', 'Art-Net', 'sACN'}

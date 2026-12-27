# geste.ps1 — envoie un clic droit ou un texte à la fenêtre du Studio lancé depuis un dossier donné, et à elle seule.
# Sert aux captures : le banc d'essai du Studio ne simule que le bouton gauche et les touches.
# Usage : geste.ps1 -Dossier <dossier du programme> -X 100 -Y 200, ou -Texte "mot"
# -Signal <fichier> : fichier créé une fois le geste envoyé.
param([string]$Dossier, [int]$X, [int]$Y, [string]$Texte = "", [string]$Signal = "")
Add-Type @"
using System; using System.Runtime.InteropServices;
public static class Souris { [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern bool PostMessageW(IntPtr h, uint m, IntPtr w, IntPtr l); }
"@
$Dossier = $Dossier.Replace('/', '\')
$cible = Get-Process bbfx-studio -ErrorAction SilentlyContinue |
    Where-Object { $_.Path -and $_.Path.StartsWith($Dossier, [StringComparison]::OrdinalIgnoreCase) } | Select-Object -First 1
if (-not $cible) { "aucun Studio dans $Dossier"; exit 1 }
$h = $cible.MainWindowHandle
if ($Texte) {
    foreach ($lettre in $Texte.ToCharArray()) { [void][Souris]::PostMessageW($h, 0x0102, [IntPtr][int]$lettre, [IntPtr]1) }
} else {
    $place = [IntPtr](($Y -shl 16) -bor ($X -band 0xFFFF))
    [void][Souris]::PostMessageW($h, 0x0200, [IntPtr]0, $place)
    [void][Souris]::PostMessageW($h, 0x0204, [IntPtr]2, $place)
    [void][Souris]::PostMessageW($h, 0x0205, [IntPtr]0, $place)
}
if ($Signal) { Set-Content $Signal "fait" }

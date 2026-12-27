-- known_failures.lua — défauts connus, en attente de leur correction
--
-- Un contrôle listé ici n'échoue pas la recette tant que son défaut existe. Dès qu'il
-- passe, la recette échoue et demande de retirer la ligne. La liste doit être vide à la
-- fin du lot 6 de la 3.5.3.
--
-- ["identifiant exact du contrôle"] = "itération qui le corrige"
return {
}

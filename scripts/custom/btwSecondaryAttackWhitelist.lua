-- RC12 strict whitelist for external/static offensive spells.
-- CoreScripts 0.8.1 does not expose a reliable effect table for every static ESP/ESM
-- spell at this point, so unknown spellbook entries are deliberately NOT assumed to
-- be attacks. Add exact refIds here only after their damaging/offensive effects are
-- verified. Generated BTW projectile skills are admitted automatically by btwSkills.lua.
return {
    -- ["verified_static_attack_spell_refid"] = "Отображаемое название",
}

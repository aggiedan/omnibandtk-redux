set loc ja

::msgcat::mcset $loc Weak Šã
::msgcat::mcset $loc Hungry ‹ó• 
::msgcat::mcset $loc Full –• 
::msgcat::mcset $loc Gorged H‰ß‚¬

::msgcat::mcset $loc Blind –Ó–Ú
::msgcat::mcset $loc Confused ¬—
::msgcat::mcset $loc Afraid ‹°•|
::msgcat::mcset $loc Poisoned “Å
::msgcat::mcset $loc Paralyzed! –ƒáƒó‘ÔI

::msgcat::mcset $loc "Rest %d" "‹x‘§ %d"
::msgcat::mcset $loc "Rest *****"  "‹x‘§ *****"
::msgcat::mcset $loc "Rest &&&&&" "‹x‘§ &&&&&"
::msgcat::mcset $loc "Rep. %d" "‰ñ” %d"
::msgcat::mcset $loc "Repeat %d" "‰ñ” %d"
::msgcat::mcset $loc Searching ’Tõ’†

if {[variant OANGBANDTK]} {
::msgcat::mcset $loc Normal ’Êí
::msgcat::mcset $loc Mouse ‘l
::msgcat::mcset $loc Ferret êŒ
::msgcat::mcset $loc Hound ƒnƒEƒ“ƒh
::msgcat::mcset $loc Gazelle ƒKƒ[ƒ‹
::msgcat::mcset $loc Lion ƒ‰ƒCƒIƒ“
::msgcat::mcset $loc Ent ƒGƒ“ƒg
::msgcat::mcset $loc Bat åå•
::msgcat::mcset $loc Werewolf l˜T
::msgcat::mcset $loc Vampire ‹zŒŒ‹S
::msgcat::mcset $loc Wyrm
}

::msgcat::mcset $loc "Fast (%+d)" "‰Á‘¬ (%+d)"
::msgcat::mcset $loc "Slow (%+d)" "Œ¸‘¬ (%+d)"

::msgcat::mcset $loc Study ŠwK

::msgcat::mcset $loc "Mortal Wound" ’v–½
::msgcat::mcset $loc "Deep gash" ‚Ğ‚Ç‚¢[è
::msgcat::mcset $loc "Severe cut" d
::msgcat::mcset $loc "Nasty cut" ‘å•Ï‚È
::msgcat::mcset $loc "Bad cut" ‚Ğ‚Ç‚¢
::msgcat::mcset $loc "Light cut" Œy
::msgcat::mcset $loc Graze ‚©‚·‚è

::msgcat::mcset $loc "Knocked out" ˆÓ¯•s–¾—Ä
::msgcat::mcset $loc "Heavy stun" ‚Ğ‚Ç‚­NO
::msgcat::mcset $loc Stun NO

::msgcat::mcset $loc Wizard ƒEƒBƒU[ƒh
::msgcat::mcset $loc Winner Ÿ—˜Ò

#
# Extra status messages
#
::msgcat::mcset $loc Blessed j•Ÿ
::msgcat::mcset $loc Hero ƒq[ƒ[
::msgcat::mcset $loc Berserk ƒo[ƒTƒN
::msgcat::mcset $loc "Res Acid" ‘Ï_
::msgcat::mcset $loc "Res Cold" ‘Ï—â
::msgcat::mcset $loc "Res Elec" ‘Ï“d
::msgcat::mcset $loc "Res Fire" ‘Ï‰Î
::msgcat::mcset $loc "Res Poison" ‘Ï“Å
::msgcat::mcset $loc "Prot Evil" ‘Şˆ«
::msgcat::mcset $loc Shield ƒV[ƒ‹ƒh

if {[variant ANGBANDTK KANGBANDTK ZANGBANDTK]} {
::msgcat::mcset $loc Invulnerable –³“G
}

::msgcat::mcset $loc Faster ‰Á‘¬
::msgcat::mcset $loc Slower Œ¸‘¬
::msgcat::mcset $loc Infravision ÔŠOü‹—Í
::msgcat::mcset $loc "See Invis" “§–¾‘Ì‹”F
::msgcat::mcset $loc Recall ‹AŠÒ
::msgcat::mcset $loc Hallucinate Œ¶Šo

if {[variant KANGBANDTK]} {
::msgcat::mcset $loc "T/S Anchor"
::msgcat::mcset $loc Ghostly
::msgcat::mcset $loc Invisible
::msgcat::mcset $loc "Res Cha/Con"
::msgcat::mcset $loc "Res Lig/Dar"
::msgcat::mcset $loc "Res Sou/Sha"
::msgcat::mcset $loc "Res Nether"
::msgcat::mcset $loc "Res Nexus"
::msgcat::mcset $loc "Levitate"
::msgcat::mcset $loc "Sus Str"
::msgcat::mcset $loc "Sus Int"
::msgcat::mcset $loc "Sus Wis"
::msgcat::mcset $loc "Sus Dex"
::msgcat::mcset $loc "Sus Con"
::msgcat::mcset $loc "Sus Chr"
}

if {[variant OANGBANDTK]} {
::msgcat::mcset $loc "Att Acid"
::msgcat::mcset $loc "Att Elec"
::msgcat::mcset $loc "Att Fire"
::msgcat::mcset $loc "Att Cold"
::msgcat::mcset $loc "Att Poison"
::msgcat::mcset $loc ESP
::msgcat::mcset $loc "Res Magic"
::msgcat::mcset $loc Stealth
}

if {[variant ZANGBANDTK]} {
::msgcat::mcset $loc ESP
::msgcat::mcset $loc Wraith —H‘Ì
}


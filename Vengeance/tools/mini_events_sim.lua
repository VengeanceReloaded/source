-- Plays every event of a MiniEvents.lua against a pretend game. Run by mini_events_check.py; can be run alone:
--   lua mini_events_sim.lua <MiniEvents.lua> [rounds]
-- It stands in for the functions of Strategic/MiniEvents.cpp, sends both answers of every event through many squads
-- (alone, two, eight, in the helicopter, on the road, in town, nobody) with every follow-up, and reports: script
-- errors, texts over the game's limits, an event that does not end or ends twice, a follow-up that does not exist,
-- an unknown town, skill, stat or merc number.
local path, rounds = arg[1], tonumber(arg[2] or 300)
local faults, seen = {}, {}
local current = "start"
local function fault(text)
	local key = current .. ": " .. text
	if not faults[key] then faults[key] = true; faults[#faults + 1] = key end
end

local NAMES = { "Hurricane", "Commander", "Stephenson", "Headhunter", "Frankenste", "Conquistad", "Bloodhound", "Mastermind" }
local game

local function merc(id)
	for _, m in ipairs(game.mercs) do if m.id == id then return m end end
	fault("no merc with number " .. tostring(id))
end
local function at(m, x, y, z) return m.x == x and m.y == y and m.z == z end
local function pick(list)
	if #list == 0 then return false, "", 0 end
	local m = list[math.random(#list)]
	return true, m.name, m.id
end
local function num(v, what) if type(v) ~= "number" then fault(what .. " is " .. tostring(v)) return 0 end return v end
local function skillok(s) if type(s) ~= "number" or s < 1 or s > 25 then fault("skill " .. tostring(s)) end end
local function statok(s) if type(s) ~= "number" or s < 0 or s > 10 then fault("stat " .. tostring(s)) end end
local function text(s, limit, what)
	if type(s) ~= "string" then fault(what .. " is not a text") return end
	if #s > limit then fault(string.format("%s has %d characters, limit %d: %s...", what, #s, limit, s:sub(1, 60))) end
	if s:find("%%") then fault(what .. " has a stray % sign") end
end

-- V:R's towns by sector, filled in by the caller in town_map.lua style: TOWNMAP[y][x]
TOWNMAP = TOWNMAP or {}
local function town(x, y) return (TOWNMAP[y] and TOWNMAP[y][x]) or 0 end

function CResolveEvent(s, id, hours)
	text(s, 450, "result text")
	game.resolved = game.resolved + 1
	game.next, game.hours = id, hours
end
function CMsgBox(a, b, body) text(a, 60, "first button"); text(b, 60, "second button"); text(body, 450, "event text") game.box = true end
function CScreenMsg(s) text(s, 250, "message line") end
function CAddIntel(n) num(n, "intel") return true end
function CAddMoneyToPlayerAccount(n, zero)
	num(n, "money")
	if n < 0 and zero == nil then fault("money is taken without saying what happens when there is too little") end
	return true
end
function CAddSkill(id, s) merc(id); skillok(s) end
function CAddTownLoyalty(t, n) if type(t) ~= "number" or t < 1 or t > 14 then fault("town " .. tostring(t)) end num(n, "loyalty") end
function CAdjustBreathMax(id, n) merc(id) num(n, "breath") end
function CAdjustEnemyStrengthInSector(x, y) num(x, "x") num(y, "y") end
function CAdjustMorale(id, n) merc(id) num(n, "morale") end
function CAdjustStat(id, s, n) merc(id) statok(s) num(n, "stat change") end
function CAdjustVehicleFuel(id) local m = merc(id) if m and not m.vehicle then fault("fuel for a merc in no vehicle") end return true, "Humvee" end
function CAdjustVehicleHealth(id) merc(id) return true, "Humvee" end
function CApplyDamage(id, n) merc(id) num(n, "damage") end
function CApplyPermanentStatDamage(id, s) merc(id) statok(s) end
function CCheckForAssignment() return pick({}) end
function CCheckForSkill(s, x, y, z)
	skillok(s)
	if x and not y and not merc(x) then return false, "", 0 end
	local list = {}
	for _, m in ipairs(game.mercs) do
		if m.skills[s] and (not x or (not y and m.id == x) or (y and at(m, x, y, z))) then list[#list + 1] = m end
	end
	return pick(list)
end
function CCheckForSleep() return false end
function CCheckForTravel(id) local m = merc(id) return m.foot or m.vehicle or m.heli or false end
function CCheckForTravelOnFoot(id) return merc(id).foot or false end
function CCheckForTravelInHelicopter(id) return merc(id).heli or false end
function CCreateMilitia(a, b, c, x, y) num(a, "militia") num(x, "x") num(y, "y") end
function CGetCoordinates(id) local m = merc(id) if m then return m.x, m.y, m.z end return 0, 0, 0 end
function CGetHealth(id) local m = merc(id) if m then return 70, 80 end return 0, 0 end
function CGetHoursRemainingOnMiniEvent(id) return merc(id).hours end
function CGetSectorIDString(x, y) return "N4: Burton, SAM Site" end
function CGetSkills(id) local t = {} for s in pairs(merc(id).skills) do t[#t + 1] = s end return t end
function CGetStat(s, x, y, z)
	statok(s)
	if z ~= nil then
		for _, m in ipairs(game.mercs) do if at(m, x, y, z) then return m.stat, m.name, m.id end end
	elseif x then local m = merc(x) if m then return m.stat, m.name, m.id end end
	if not game.mercs[1] then fault("a stat is asked for when there is nobody: the game would crash") return 0, "", 0 end
	return game.mercs[1].stat, game.mercs[1].name, game.mercs[1].id
end
function CGetProgress() return game.progress end
function CGetTownId(x, y) return town(x, y), "Palacio Island" end
function CSendMercOnMiniEvent(id, h)
	local m = merc(id)
	num(h, "hours")
	if m then
		if m.z >= 9 then fault("sent away twice without being put in a sector first: never comes back to the surface") end
		m.hours = h; m.z = m.z + 9; m.foot, m.vehicle, m.heli = nil
	end
end
function CSetEnemyGroupVisibility() end
function CSetMercCoordinates(id, x, y, z)
	local m = merc(id)
	if m then m.x, m.y, m.z = x, y, z end
	seen["puts a merc in sector " .. string.char(64 + y) .. x] = true
end

setmetatable(_G, { __index = function(_, name)
	if type(name) == "string" and name:match("^C%u") then fault("the game has no function " .. name) end
end })
assert(loadfile(path))()

local SQUADS = { "nobody", "alone", "two", "eight", "heli", "road", "foot", "town", "sanmona", "busy" }
local function newgame(kind)
	game = { mercs = {}, progress = math.random(0, 100) }
	local n = ({ nobody = 0, alone = 1, two = 2 })[kind] or 8
	for i = 1, n do
		-- V:R's character numbers go past 255
		local m = { name = NAMES[i], id = 400 + i * 20, x = 9, y = 1, z = 0, hours = 0, skills = {}, stat = math.random(20, 100) }
		for _ = 1, math.random(0, 4) do m.skills[math.random(25)] = true end
		if kind == "heli" or kind == "road" or kind == "foot" then m[kind == "road" and "vehicle" or kind] = true m.x = 8 m.y = 5 end
		if kind == "town" then m.x, m.y = 13, 3 + i % 2 end
		if kind == "sanmona" then m.x, m.y = 5, 3 end
		if kind == "busy" then m.hours = 5 m.z = 9 end
		game.mercs[i] = m
	end
end
local function list() local t = {} for _, m in ipairs(game.mercs) do t[m.name] = m.id end return t end

-- an event and all that follows it
local function play(where, start)
	local id
	game.box, game.resolved = false, 0
	local ok, err = pcall(start)
	local steps = 0
	while true do
		if not ok then fault("script error: " .. tostring(err):gsub("^.*MiniEvents.lua", "line")) return end
		if not game.box then fault("no box came up") return end
		game.next, game.hours = nil, nil
		ok, err = pcall(ResolveMsgBox, math.random(2) == 1)
		if not ok then fault("script error: " .. tostring(err):gsub("^.*MiniEvents.lua", "line")) return end
		if game.resolved ~= 1 then fault("ended " .. game.resolved .. " times") return end
		if not game.next then return end
		id = game.next
		if not rawget(HiddenEvents, id) then fault("follow-up " .. tostring(id) .. " does not exist") return end
		seen["follow-up " .. id] = true
		for _, m in ipairs(game.mercs) do
			if m.hours > 0 then
				m.hours = m.hours - (game.hours or 24)
				if m.hours <= 0 then m.hours = 0 m.z = m.z - 9 end
			end
		end
		-- now and then somebody leaves in between
		if math.random(20) == 1 then table.remove(game.mercs) end
		current = "follow-up " .. id
		game.box, game.resolved = false, 0
		ok, err = pcall(BeginSpecificEvent, id, list())
		steps = steps + 1
		if steps > 20 then fault("follow-ups without end") return end
	end
end

for n in ipairs(Events) do
	for round = 1, rounds do
		for _, kind in ipairs(SQUADS) do
			newgame(kind)
			local any = false
			for _, m in ipairs(game.mercs) do any = any or m.hours == 0 end
			if any then
				current = "event " .. n .. ", squad " .. kind
				play(kind, function() ShowMsgBox(Events[n].INIT((function()
					local t = {} for _, m in ipairs(game.mercs) do if m.hours == 0 then t[m.name] = m.id end end return t end)())) end)
			end
		end
	end
end
for round = 1, rounds do
	for _, kind in ipairs(SQUADS) do
		newgame(kind)
		current = "a random event, squad " .. kind
		play(kind, function() BeginRandomEvent(list()) end)
	end
end

local list2 = {}
for k in pairs(seen) do list2[#list2 + 1] = k end
table.sort(list2)
print("reached: " .. table.concat(list2, "; "))
print(#faults .. " faults")
for _, f in ipairs(faults) do print("FAULT " .. f) end
os.exit(#faults > 0 and 1 or 0)

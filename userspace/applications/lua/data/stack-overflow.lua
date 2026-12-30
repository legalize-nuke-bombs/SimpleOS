local source = "return " .. string.rep("(", 1000) .. "1" .. string.rep(")", 1000)
local fn, message = load(source)
assert(fn == nil)
assert(tostring(message):find("C stack overflow", 1, true))

local count = 0
local coro = false
for i = 1, 1000 do
    local previous = coro
    coro = coroutine.create(function()
        local pending <close> = setmetatable({}, {__close = function()
            count = count + 1
            if previous then
                assert(coroutine.close(previous))
            end
        end})
        coroutine.yield()
    end)
    assert(coroutine.resume(coro))
end
local ok, result = coroutine.close(coro)
assert(not ok and tostring(result):find("C stack overflow", 1, true))

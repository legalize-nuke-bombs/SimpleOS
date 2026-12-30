do
    local co = coroutine.wrap(function()
        local pending <close> = setmetatable({}, {
            __close = function()
                coroutine.close()
            end
        })
        error("y")
    end)
    local ok, message = pcall(co)
    assert(not ok)
    assert(type(message) == "string" and message:find("cannot close self", 1, true))
end

do
    setmetatable({}, {
        __gc = function()
            coroutine.close()
        end
    })
    coroutine.wrap(collectgarbage)()
    assert(collectgarbage("isrunning") == true)
    assert(type(collectgarbage("count")) == "number")
end

do
    local function f1()
        return debug.getinfo(1, "t").extraargs
    end
    local f2 = setmetatable({}, {__call = function()
        return f1()
    end})
    assert(f2() == 0)
    local f3 = setmetatable({}, {__call = f1})
    local f4 = setmetatable({}, {__call = f3})
    local function f5()
        return f4()
    end
    assert(f5() == 2)
end

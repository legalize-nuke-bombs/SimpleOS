local module = require("mymod")
assert(module.value == 42)
assert(package.cpath == "")
assert(os.execute() == false)
assert(os.execute("unsupported") == nil)
assert(not pcall(os.tmpname))
assert(os.clock() >= 0)
for i = 0 / 0, 1 do
    error("NaN loop executed")
end
assert(1 / (-0.0 - 0) == -math.huge)

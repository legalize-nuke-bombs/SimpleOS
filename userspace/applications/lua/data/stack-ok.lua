local function nest(depth)
    if depth == 0 then
        return true
    end
    local ok, result = pcall(nest, depth - 1)
    return ok, result
end

local ok, result = nest(180)
assert(ok and result == true)

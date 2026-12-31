local function run_line(line)
    local args = {}
    for word in string.gmatch(line, "%S+") do
        args[#args + 1] = word
    end
    if #args == 0 then
        return
    end
    if #args > 64 then
        print("too many arguments")
        return
    end

    local exit_code = execute(table.unpack(args))
    if exit_code ~= nil then
        print("\nProcess finished with exit code " .. exit_code)
    end
end

while true do
    io.write(">")
    io.flush()

    local line, message = readline()
    if message ~= nil then
        error(message, 0)
    end
    if line == nil then
        return
    end
    run_line(line)
end

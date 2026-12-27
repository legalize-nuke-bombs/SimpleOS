local argument_count = select("#", ...)
if argument_count == 0 then
    io.stderr:write("usage: cat <path> [path ...]\n")
    os.exit(1)
end

for index = 1, argument_count do
    local path = select(index, ...)
    local file, message = io.open(path, "rb")
    if not file then
        io.stderr:write("cat: ", message, "\n")
        os.exit(1)
    end

    while true do
        local chunk = file:read(4096)
        if not chunk then
            break
        end
        io.stdout:write(chunk)
    end

    file:close()
end

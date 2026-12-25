local Tools = {}

function Tools.isPlatformWindows()
    return util.strContains(util.platformInfo(), "win", false)
end

function Tools.getAppName()
    if Tools.isPlatformWindows() then
        return "luaexec.exe"
    else
        return "./luaexec"
    end
end

function Tools.make()
    local application = './luaexec'
    local cmake_cmd = 'cmake -S . -B build'
    local make_cmd = 'cmake --build build'

    if Tools.isPlatformWindows() then
        application = 'luaexec.exe'
        cmake_cmd = cmake_cmd .. ' -G "MinGW Makefiles"'
    end

    print('Make started ...\n')

    util.pathRemove(application)
    os.execute(cmake_cmd)
    os.execute(make_cmd)

    if not util.isPathFile(application) then
        print('Make fail.\n')
        return false
    end

    print('Make success.\n')
    return true
end

return Tools

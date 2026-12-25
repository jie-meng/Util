function forceCopyFile(src, dst)
    local path, _ = util.splitPathname(dst)
    if not (util.strEndWith(path, '.svn') or util.strEndWith(path, '.git')) then
        if util.mkFullDir(path) then
            return util.fileCopy(src, dst, false)
        end
    end
    
    return false
end

print('Start install luaexeclib ...')

local idx = string.find(package.path, ';')
if not idx then
    print('Install luaexeclib failed.')
    os.exit(-1)
end

local first_dir = util.splitPathname(string.sub(package.path, 1, idx-1))
-- first_dir is shared with other lua modules, never remove it
print('Copy new luaexeclib files to path: ' .. first_dir)
local files = util.findFilesInDirRecursively(util.currentPath() .. '/luaexeclib')
for _, v in ipairs(files) do
    local dest = util.strReplace(v, util.currentPath() .. '/luaexeclib', first_dir)
    if forceCopyFile(v, dest) then
        print(string.format('Copy "%s"  ---->  "%s"', v, dest))
    else
        print(string.format('Copy "%s" to "%s" failed, check write permission.', v, dest))
        os.exit(-1)
    end
end

print('Install luaexeclib finished')

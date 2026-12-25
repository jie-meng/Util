#include "file.hpp"
#include <fstream>

#ifdef _PLATFORM_WINDOWS_
#include <io.h>
#include <direct.h>
#include <shlwapi.h>
#endif
#ifdef _PLATFORM_UNIX_
#include <unistd.h>
#include <dirent.h>
#include <ftw.h>
#include <sys/types.h>
#include <sys/stat.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
#endif

namespace util
{

using namespace std;

std::string readTextFile(const std::string& file)
{
    std::string content("");
    std::ifstream ifs(file.c_str());
    if (ifs.is_open())
    {
        std::string line("");
        while(!ifs.eof())
        {
            std::getline(ifs, line);
            content += line + "\n";
        }
        ifs.close();

        if (content.size() > 0)
        {
            std::string::iterator it = content.end();
            --it;
            if (*it == '\n')
                content.erase(it);
        }
    }
    return content;
}

bool writeTextFile(const std::string& file, const std::string& content, bool append)
{
    std::ofstream ofs;
    if (append)
        ofs.open(file.c_str(), std::ios::out | std::ios::app);
    else
        ofs.open(file.c_str());

    if (ofs.is_open())
    {
        ofs<<content;
        ofs.close();
        return true;
    }
    else
    {
        return false;
    }
}

bool createBinaryFile(const std::string& file, uint64_t file_size, char default_data)
{
    std::ofstream ofs(file.c_str(), std::ios::binary);
    if (!ofs.is_open())
        return false;

    if (file_size > 0)
    {
        char buf[1024*1024];
        memset(buf, default_data, sizeof(buf));
        uint64_t i = 0;
        while(i + sizeof(buf) < file_size)
        {
            ofs.write(buf, sizeof(buf));
            i += sizeof(buf);
        }
        ofs.write(buf, file_size - i);
        return true;
    }
    else if (0 == file_size)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool readBinaryFile(const std::string& file, char* pout_buf, size_t read_len, std::streamoff offset, std::ios::seekdir pos)
{
    if (0 == pout_buf)
        return false;

    std::ifstream ifs(file.c_str(), std::ios::binary);
    if (ifs.is_open())
    {
        ifs.seekg(offset, pos);
        ifs.read(pout_buf, read_len);
        return true;
    }
    else
    {
        return false;
    }
}

bool writeBinaryFile(const std::string& file, char* pbuf, size_t write_len, bool append)
{
    if (0 == pbuf)
        return false;

    std::ios_base::openmode openmode = std::ios::binary | std::ios::out;
    if (append)
        openmode = std::ios::binary | std::ios::out | std::ios::app;

    std::ofstream ofs(file.c_str(), openmode);
    if (ofs.is_open())
    {
        ofs.write(pbuf, write_len);
        return true;
    }
    else
    {
        return false;
    }
}

bool overwriteBinaryFile(const std::string& file, char* pbuf, size_t write_len, std::streamoff offset, std::ios::seekdir pos)
{
    if (0 == pbuf)
        return false;

    std::ofstream ofs(file.c_str(), std::ios::binary | std::ios::in | std::ios::out);
    if (ofs.is_open())
    {
        ofs.seekp(offset, pos);
        ofs.write(pbuf, write_len);
        return true;
    }
    else
    {
        return false;
    }
}

bool fileCopy(const std::string& src, const std::string& dst, bool fail_if_exist)
{
    if (fail_if_exist && isPathExists(dst)) return false;

    std::ifstream ifs(src.c_str(), std::ios::binary);
    if (!ifs.is_open()) return false;

    char buf[kBufSize];
    std::ofstream ofs(dst.c_str(), std::ios::binary);

    while (!ifs.eof())
    {
        ifs.read(buf, sizeof(buf));
        ofs.write(buf, ifs.gcount());
    }

    return true;
}

bool fileCopyFullPath(const std::string& src, const std::string& dst, bool fail_if_exist)
{
    auto path_name = splitPathname(dst);
    return (isPathDir(path_name.first) || mkFullDir(path_name.first)) ? fileCopy(src, dst, fail_if_exist) : false;
}

void copyTree(const std::string& src, const std::string& dst, bool overwrite_exist_file)
{
    if (isPathFile(src))
    {
        fileCopyFullPath(src, dst, !overwrite_exist_file);
        return;
    }

    auto formatted_src = strReplaceAll(src, "\\", "/");
    auto formatted_dst = strReplaceAll(dst, "\\", "/");

    if (strEndWith(formatted_src, "/"))
    {
        formatted_src = strLeft(formatted_src, formatted_src.length() - 1);
    }

    if (strEndWith(formatted_dst, "/"))
    {
        formatted_dst = strLeft(formatted_dst, formatted_dst.length() - 1);
    }

    vector<string> out_vec;
    PathFilterRecursive< vector<string> > pfr(out_vec);
    listFiles(formatted_src, out_vec, &pfr);

    for (auto it = out_vec.begin(); it != out_vec.end(); ++it)
    {
        auto relative_path = strReplace(*it, formatted_src, "");
        if (isPathFile(*it))
        {
            fileCopyFullPath(*it, formatted_dst + relative_path, !overwrite_exist_file);
        }
        else if (isPathDir(*it))
        {
            mkFullDir(formatted_dst + relative_path);
        }
    }
}

uint64_t fileSize(const std::string& file)
{
    if (!isPathFile(file))
        return (uint64_t)(-1);

    std::ifstream in(file.c_str(), std::ifstream::ate | std::ifstream::binary);
    return in.tellg();
}

std::string fileExtension(const std::string& file)
{
    size_t found = file.find_last_of(".");
    if (found == std::string::npos)
        return "";
    else
        return file.substr(found + 1);
}

std::string fileBaseName(const std::string& file)
{
    std::string str = splitPathname(file).second;
    size_t found = str.find_last_of(".");
    if (found == std::string::npos)
        return str;
    else
        return str.substr(0, found);
}

bool isTextFile(const std::string& file)
{
    if (!isPathFile(file))
        return false;

    FILE *fp = fopen(file.c_str(), "rb");  
    long white_list_char_count = 0;  
    int read_len;  
    unsigned char byte;  
    while ((read_len = fread(&byte, 1, 1, fp)) > 0)  
    {  
        if (byte == 9 || byte == 10 || byte == 13 || (byte >= 32 && byte <= 255))  
            white_list_char_count++;  
        else if ((byte <= 6) || (byte >= 14 && byte <= 31))  
            return 0;  
    }  
    fclose(fp);  
    return (white_list_char_count >= 1) ? 1 : 0;
}

std::pair<std::string, std::string> splitPathname(const std::string& str)
{
    size_t found = str.find_last_of("/\\");
    if (found == std::string::npos)
        return std::make_pair(".", str);
    else
        return std::make_pair(str.substr(0, found), str.substr(found + 1));
}

#ifdef _PLATFORM_WINDOWS_
time_t systemTimeToTime_t(const SYSTEMTIME& st)
{
    tm tmptm = {st.wSecond,
                st.wMinute,
                st.wHour,
                st.wDay,
                st.wMonth - 1,
                st.wYear - 1900,
                st.wDayOfWeek,
                0,
                0};
    return ::mktime(&tmptm);
}
#endif

DateTime fileTime(const std::string& file, E_FileTime ft)
{
#ifdef _PLATFORM_WINDOWS_
    WIN32_FILE_ATTRIBUTE_DATA wfad;
    if (!::GetFileAttributesExA(file.c_str(), ::GetFileExInfoStandard, &wfad))
        return DateTime((time_t)0);

    FILETIME ftlocal;
    SYSTEMTIME st;
    switch (ft)
    {
        case FtCreationTime:
            FileTimeToLocalFileTime(&wfad.ftCreationTime, &ftlocal);
            break;
        case FtLastWriteTime:
            FileTimeToLocalFileTime(&wfad.ftLastWriteTime, &ftlocal);
            break;
        case FtLastAccessTime:
            FileTimeToLocalFileTime(&wfad.ftLastAccessTime, &ftlocal);
            break;
        default:
            return DateTime((time_t)0);
    }

    FileTimeToSystemTime(&ftlocal, &st);
    return DateTime(systemTimeToTime_t(st));

#endif // _PLATFORM_WINDOWS_
#ifdef _PLATFORM_UNIX_
    struct stat buf;
    if (0 != ::stat(file.c_str(), &buf))
        return DateTime((time_t)0);

    time_t timet = 0;
    switch (ft)
    {
        case FtCreationTime:
            timet = buf.st_ctime;
            break;
        case FtLastWriteTime:
            timet = buf.st_mtime;
            break;
        case FtLastAccessTime:
            timet = buf.st_atime;
            break;
        default:
            timet = 0;
            break;
    }

    return DateTime(timet);
#endif // _PLATFORM_UNIX_
}

std::string appPath()
{
    char buf[kMaxPathLen];
    memset(buf, 0, sizeof(buf));

#ifdef _PLATFORM_WINDOWS_
    GetModuleFileNameA(NULL, buf, sizeof(buf));
    return strReplaceAll(std::string(buf), "\\", "/");
#endif // _PLATFORM_WINDOWS_

#ifdef _PLATFORM_UNIX_
#ifdef __APPLE__
    uint32_t buf_size = kMaxPathLen;
    if (!_NSGetExecutablePath(buf, &buf_size))
        return std::string(buf);
    else
        return "";

#else
    std::string link = strFormat("/proc/%d/exe", getpid());
    readlink(link.c_str(), buf, sizeof(buf));
    return std::string(buf);
#endif

#endif // _PLATFORM_UNIX_
}

std::string currentPath()
{
    size_t i = 1;
    while (true)
    {
        Memory<char> m(i * kMaxPathLen);
        char* p = ::getcwd(m.buf(), m.size());
        if (p)
        {
            std::string cwd = std::string(p);
            return strReplaceAll(cwd, "\\", "/");
        }
        else
        {
            ++i;
        }
    }
}

bool setCurrentPath(const std::string& dir)
{
    return 0 == ::chdir(dir.c_str());
}

std::string relativePathToAbsolutePath(const std::string& path)
{
    std::string path_format = strReplaceAll(path, "\\", "/");

    //linux absolute path
    if (strStartWith(path_format, "/"))
        return path_format;

    //windows absolute path
    if (path_format.length() >= 2 && path_format[1] == ':')
        return path_format;

    if (strStartWith(path_format, "./"))
        path_format = strRight(path_format, path_format.length() - 2);

    return currentPath() + "/" + path_format;
}

bool isPathExists(const std::string& path)
{
#ifdef _PLATFORM_WINDOWS_
    return ::PathFileExistsA(path.c_str());
#endif
#ifdef _PLATFORM_UNIX_
    return 0 == ::access(path.c_str(), F_OK);
#endif
}

bool isPathDir(const std::string& path)
{
#ifdef _PLATFORM_WINDOWS_
    return ::PathIsDirectoryA(path.c_str());
#endif
#ifdef _PLATFORM_UNIX_
    struct stat info;
    if (0 != stat(path.c_str(), &info))
        return false;

    return S_ISDIR(info.st_mode);
#endif
}

bool isPathFile(const std::string& path)
{
    if (isPathExists(path) && !isPathDir(path))
        return true;
    else
        return false;
}

bool isPathEmpty(const std::string& path)
{
    if (!isPathDir(path))
        return false;

#ifdef _PLATFORM_WINDOWS_
    return ::PathIsDirectoryEmptyA(path.c_str());
#endif
#ifdef _PLATFORM_UNIX_
    DIR* pdir = ::opendir(path.c_str());
    if (!pdir)
        return false;

    bool empty = true;
    struct dirent* pdirent = 0;
    while (empty && (pdirent = ::readdir(pdir)) != 0)
    {
        std::string name(pdirent->d_name);
        if (name != "." && name != "..")
            empty = false;
    }
    ::closedir(pdir);
    return empty;
#endif
}

namespace
{

#ifdef _PLATFORM_WINDOWS_
void removeTree(const std::string& path)
{
    DWORD attr = ::GetFileAttributesA(path.c_str());
    if (INVALID_FILE_ATTRIBUTES == attr)
        return;

    if (attr & FILE_ATTRIBUTE_READONLY)
        ::SetFileAttributesA(path.c_str(), attr & ~FILE_ATTRIBUTE_READONLY);

    if (!(attr & FILE_ATTRIBUTE_DIRECTORY))
    {
        ::DeleteFileA(path.c_str());
        return;
    }

    //do not follow junctions and directory symlinks
    if (!(attr & FILE_ATTRIBUTE_REPARSE_POINT))
    {
        WIN32_FIND_DATAA data;
        HANDLE hfind = ::FindFirstFileA((path + "\\*").c_str(), &data);
        if (INVALID_HANDLE_VALUE != hfind)
        {
            do
            {
                std::string name(data.cFileName);
                if (name != "." && name != "..")
                    removeTree(path + "\\" + name);
            } while (::FindNextFileA(hfind, &data));
            ::FindClose(hfind);
        }
    }

    ::RemoveDirectoryA(path.c_str());
}
#endif
#ifdef _PLATFORM_UNIX_
int removeTreeEntry(const char* path, const struct stat*, int, struct FTW*)
{
    //always continue, remove as much as possible
    ::remove(path);
    return 0;
}

void removeTree(const std::string& path)
{
    //FTW_PHYS: do not follow symlinks
    ::nftw(path.c_str(), removeTreeEntry, 16, FTW_DEPTH | FTW_PHYS);
}
#endif

} // namespace

void pathRemoveAll(const std::string& path)
{
    //refuse root, "." and "..", as "rm -rf" does
    std::string trimmed = strTrimRightEx(strReplaceAll(path, "\\", "/"), "/");
    std::string::size_type pos = trimmed.rfind('/');
    std::string name = (std::string::npos == pos) ? trimmed : trimmed.substr(pos + 1);
    if (name.empty() || name == "." || name == "..")
        return;

    removeTree(path);
}

bool pathRemove(const std::string& path)
{
    if (!isPathExists(path))
        return false;

    if (isPathFile(path))
        return 0 == ::remove(path.c_str());

    if (isPathDir(path))
        return 0 == ::rmdir(path.c_str());

    return false;
}

bool pathRename(const std::string& src_path, const std::string& dest_path)
{
    return 0 == rename(src_path.c_str(), dest_path.c_str());
}

bool mkDir(const std::string& path, bool fail_if_exist)
{
    if (!fail_if_exist && isPathDir(path))
    {
        return true;
    }

#ifdef _PLATFORM_WINDOWS_
        return 0 == ::mkdir(path.c_str());
#endif
#ifdef _PLATFORM_UNIX_
        return 0 == ::mkdir(path.c_str(), S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH);
#endif
}

bool mkFullDir(const std::string& path)
{
    if (isPathDir(path))
    {
        return true;
    }
    else
    {
        if (mkDir(path, false))
        {
            return true;
        }
        else
        {
            auto path_name = splitPathname(path);
            if (path_name.first != path)
            {
                return mkFullDir(path_name.first) ? mkDir(path, false) : false;
            }
            else
            {
                return false;
            }
        }
    }
}

template <class Coll>
size_t listFiles(const std::string& path, Coll& out_coll, PathFilter* pfilter)
{
    if (isPathFile(path))
        return out_coll.size();

#ifdef _PLATFORM_WINDOWS_

    //WIN32_FIND_DATA FindFileData;
    _WIN32_FIND_DATAA FindFileData;
    HANDLE hListFile = ::FindFirstFileA((path + "/*").c_str(), &FindFileData);
    if(hListFile == INVALID_HANDLE_VALUE)
    {
        return out_coll.size();
    }
    else
    {
        do
        {
            std::string name = std::string(FindFileData.cFileName);
            if ("." == name || ".." == name)
                continue;

            std::string find_file = path + "/" + name;
            if (!pfilter)
            {
                out_coll.push_back(find_file);
            }
            else
            {
                if (pfilter->filter(find_file))
                    out_coll.push_back(find_file);
            }

        } while(0 != ::FindNextFileA(hListFile, &FindFileData));
    }
    ::FindClose(hListFile);
#endif
#ifdef _PLATFORM_UNIX_
    DIR* pdir = 0;
    struct dirent* pdirent;
    if((pdir = opendir(path.c_str())) == 0)
        return out_coll.size();

    while((pdirent = readdir(pdir)) != 0)
    {
        std::string name = std::string(pdirent->d_name);
        if ("." == name || ".." == name)
            continue;

        std::string find_file = path + "/" + name;
        if (!pfilter)
        {
            out_coll.push_back(find_file);
        }
        else
        {
            if (pfilter->filter(find_file))
                out_coll.push_back(find_file);
        }
    }
    ::closedir(pdir);
#endif

    return out_coll.size();
}

size_t listFiles(const std::string& path, std::vector<std::string>& out_vec, PathFilter* pfilter)
{ return listFiles< std::vector<std::string> >(path, out_vec, pfilter); }

size_t listFiles(const std::string& path, std::list<std::string>& out_list, PathFilter* pfilter)
{ return listFiles< std::list<std::string> >(path, out_list, pfilter); }

///-------- desprecated -------//
void findFilesInDir(const std::string& dir, std::vector<std::string>& out_vec, const std::string& ext_filter)
{
    FileFilter ff(ext_filter);
    listFiles(dir, out_vec, &ff);
}

void findFilesInDir(const std::string& dir, std::list<std::string>& out_list, const std::string& ext_filter)
{
    FileFilter ff(ext_filter);
    listFiles(dir, out_list, &ff);
}

void findPathInDir(const std::string& dir, std::vector<std::string>& out_vec)
{
    DirFilter df;
    listFiles(dir, out_vec, &df);
}

void findPathInDir(const std::string& dir, std::list<std::string>& out_list)
{
    DirFilter df;
    listFiles(dir, out_list, &df);
}

void findFilesInDirRecursively(const std::string& dir, std::vector<std::string>& out_vec, const std::string& ext_filter)
{
    FileFilterRecursive< vector<string> > ffr(out_vec, ext_filter);
    listFiles(dir, out_vec, &ffr);
}

void findFilesInDirRecursively(const std::string& dir, std::list<std::string>& out_list, const std::string& ext_filter)
{
    FileFilterRecursive< list<string> > ffr(out_list, ext_filter);
    listFiles(dir, out_list, &ffr);
}
///---------------------------//

} // namespace util

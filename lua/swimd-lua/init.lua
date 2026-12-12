local M = {}

M.timer = nil

M.setup = function()
    M.setup_libs()
    M.load_libs()

    local swimd = require("swimd")
    swimd.init(M.log_path())

    local cwd = vim.fn.getcwd()
    M.setup_workspace(cwd)

    vim.api.nvim_create_autocmd("DirChanged", {
        callback = function(args)
            local new_dir = args.file
            M.setup_workspace(new_dir)
        end,
    })

    vim.api.nvim_create_user_command("SwimdGit", M.open_picker_git_cmd, { nargs = "?", })
    vim.api.nvim_create_user_command("SwimdFiles", M.open_picker_files_cmd, { nargs = "?", })
    vim.api.nvim_create_user_command("SwimdRefresh", M.refresh, { nargs = 0 })
    vim.api.nvim_create_user_command("SwimdLuckyGit", M.i_feel_lucky_git_cmd, { nargs = 1, })
    vim.api.nvim_create_user_command("SwimdLuckyFiles", M.i_feel_lucky_files_cmd, { nargs = 1, })
end

M.setup_workspace = function (dir)
    local swimd = require("swimd")
    if #dir > swimd.SCANNER_MAX_PATH_LENGTH then
        M.log("cwd is too long")
    else
        local res = swimd.setup_workspace(dir)
        if not res then
            M.log("failed to setup workspace")
        end
    end
end

M.setup_libs = function ()
    if M.swimd_exist_and_version_match() then
        return
    end
    M.log('updating binaries...')
    local plugin_root = M.plugin_root()
    local build_folder = plugin_root .. 'build/'
    local release_folder = plugin_root .. 'release/'
    if (M.is_linux()) then
        release_folder = release_folder .. 'linux/'
    else
        release_folder = release_folder .. 'win/'
    end
    M.clean_dir(build_folder)
    M.copy_folder_content(release_folder, build_folder);
    M.log('binaries updated')
end

M.swimd_exist_and_version_match = function ()
    local plugin_root = M.plugin_root()

    local original_version_file = plugin_root .. 'build/version'
    if not M.file_exists(original_version_file) then
        return false
    end

    local original_version = vim.fn.readfile(original_version_file)

    local new_version_file = plugin_root .. 'version'
    local new_version = vim.fn.readfile(new_version_file)

    return original_version[1] == new_version[1]
end

M.log_path = function ()
    local plugin_root = M.plugin_root()
    local result = plugin_root .. 'swimd.log'
    return result
end

M.load_libs = function ()
    local swimd_path = M.lib_path()
    local swimd_depenecies = M.dependent_libs()
    for _, deps in ipairs(swimd_depenecies) do
        package.loadlib(deps, '')
    end
    package.cpath = package.cpath .. ';' .. swimd_path
end

M.lib_path = function ()
    local plugin_root = M.plugin_root()
    local result = plugin_root .. 'build/'
    if M.is_linux() then
        result = result .. '?.so'
    else
        result = result .. '?.dll'
    end
    return result
end

M.dependent_libs = function ()
    local plugin_root = M.plugin_root()
    local result = plugin_root .. 'build/'
    if M.is_linux() then
        result = result .. 'libgit2.so'
    else
        result = result .. 'git2.dll'
    end
    return { result }
end

M.plugin_root = function ()
    return M.plugin_dir() .. '../../';
end

M.plugin_dir = function ()
    local source = debug.getinfo(1, "S").source:sub(2)
    local plugin_dir = vim.fn.fnamemodify(source, ":p:h")
    return plugin_dir .. '/'
end

M.refresh = function ()
    local swimd = require("swimd")
    swimd.refresh_workspace()
    M.log("refreshing...")
    M.start_refresh_timer()
end

M.start_refresh_timer = function ()
    if M.timer then
        return
    end
    M.timer = vim.loop.new_timer()
    M.timer:start(0, 300, vim.schedule_wrap(function()
        local swimd = require("swimd")
        local res = swimd.is_refreshing()

        local git_details = M.print_details("git", res.details[swimd.SCANNER_GIT + 1])
        local files_details = M.print_details("files", res.details[swimd.SCANNER_FILES + 1])
        local details = "[" .. git_details .. ", " .. files_details .. "]"

        if res.refreshing then
            M.log("refreshing " .. details)
        else
            M.log("refresh completed " .. details)
            M.stop_refresh_timer()
        end
    end))
end

M.print_details = function (scanner_name, status_details)
    local res = ""
    res = res .. scanner_name .. ": "
    res = res .. status_details.count

    if status_details.refreshing then
        res = res .. " refreshing"
    else
        res = res .. " completed"
    end
    return res
end

M.stop_refresh_timer = function ()
    if M.timer then
        M.timer:stop()
        M.timer:close()
        M.timer = nil
    end
end

M.open_picker_files_cmd = function (args)
    M.open_picker_files(args.fargs[1]);
end

M.open_picker_files = function (input)
    local swimd = require("swimd")
    local picker = require("swimd-lua/picker")
    picker.open("files", input, M.create_data_callback(swimd.SCANNER_FILES))
end

M.open_picker_git_cmd = function (args)
    M.open_picker_git(args.fargs[1])
end

M.open_picker_git = function (input)
    local swimd = require("swimd")
    local picker = require("swimd-lua/picker")
    if swimd.is_git_repo() then
        picker.open("git", input, M.create_data_callback(swimd.SCANNER_GIT))
    else
        picker.open("files (not in git)", input, M.create_data_callback(swimd.SCANNER_FILES))
    end
end

M.i_feel_lucky_git_cmd = function (args)
    M.i_feel_lucky_git(args.fargs[1])
end

M.i_feel_lucky_git = function (input)
    local swimd = require("swimd")
    if swimd.is_git_repo() then
        M.i_feel_lucky("git", swimd.SCANNER_GIT, input)
    else
        M.i_feel_lucky("files", swimd.SCANNER_FILES, input)
    end
end

M.i_feel_lucky_files_cmd = function (args)
    M.i_feel_lucky_files(args.fargs[1])
end

M.i_feel_lucky_files = function (input)
    local swimd = require("swimd")
    M.i_feel_lucky("files", swimd.SCANNER_FILES, input)
end

M.i_feel_lucky = function (scanner_name, scanner, input)
    local res = M.process_input(input, 1, scanner)
    if res.scan_in_progress then
        M.log("not so lucky. " .. scanner_name .. " is scanning, comeback later...")
        return
    end

    local first = res.items[1]
    if not first then
        M.log("not so lucky. no matches")
        return
    end

    if vim.fn.expand("%:p") == vim.fn.fnamemodify(first.path, ":p") then
        M.log("already lucky")
        return
    end
    vim.cmd('e ' .. vim.fn.fnameescape(first.path))
end

M.is_linux = function ()
    local os_name = vim.loop.os_uname().sysname
    return os_name == "Linux"
end

M.create_data_callback = function(scanner)
    return function (input)
        local res = M.process_input(input, 100, scanner)
        return res
    end
end

M.process_input = function (input, max_size, scanner)
    local swimd = require("swimd")
    if #input > swimd.SCANNER_MAX_NAME_LENGTH then
        input = input:sub(1, swimd.SCANNER_MAX_NAME_LENGTH)
    end
    local res = swimd.process_input(input, max_size, scanner)

    return res
end

M.file_exists = function (path)
    return vim.loop.fs_stat(path) ~= nil
end

M.folder_exists = function (path)
    return vim.loop.fs_stat(path) ~= nil
end

M.log = function(msg)
    print("[swimd-lua] " .. msg)
end

M.clean_dir = function (path)
    local files = vim.fn.readdir('.')
    for _, file in ipairs(files) do
        if file ~= "." and file ~= ".." then
            local file_path = path .. '/' .. file
            os.remove(file_path)
        end
    end
end

M.copy_folder_content = function (source_path, dest_path)
    local files = vim.fn.readdir(source_path)
    for _, file in ipairs(files) do
        if file ~= "." and file ~= ".." then
            local source_file_path = source_path .. file
            local dest_file_path = dest_path .. file
            M.copy_file(source_file_path, dest_file_path)
        end
    end
end

M.copy_file = function(source_path, dest_path)
    local input_file = io.open(source_path, "rb")
    if not input_file then return nil, "Source file not found" end

    local output_file = io.open(dest_path, "wb")
    if not output_file then
        input_file:close()
        return nil, "Cannot open destination file"
    end

    output_file:write(input_file:read("a"))

    output_file:close()
    input_file:close()
end

return M

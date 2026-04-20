import React from 'react';
import { Play, FileCode, RefreshCw, Terminal, CheckCircle, AlertCircle } from 'lucide-react';
import { IdeStatus } from '../types';

interface HeaderProps {
  files: string[];
  selectedFile: string;
  status: IdeStatus;
  onSelectFile: (filename: string) => void;
  onRun: () => void;
  onRefreshFiles: () => void;
}

const Header: React.FC<HeaderProps> = ({
  files,
  selectedFile,
  status,
  onSelectFile,
  onRun,
  onRefreshFiles
}) => {

  const getStatusBadge = () => {
    switch (status) {
      case IdeStatus.RUNNING:
        return (
          <div className="flex items-center gap-2 text-yellow-400 text-sm font-medium animate-pulse">
            <RefreshCw className="w-4 h-4 animate-spin" />
            <span>正在编译运行...</span>
          </div>
        );
      case IdeStatus.SUCCESS:
        return (
          <div className="flex items-center gap-2 text-green-400 text-sm font-medium">
            <CheckCircle className="w-4 h-4" />
            <span>执行成功</span>
          </div>
        );
      case IdeStatus.ERROR:
        return (
          <div className="flex items-center gap-2 text-red-400 text-sm font-medium">
            <AlertCircle className="w-4 h-4" />
            <span>执行失败</span>
          </div>
        );
      default:
        return (
          <div className="flex items-center gap-2 text-gray-400 text-sm font-medium">
            <Terminal className="w-4 h-4" />
            <span>就绪</span>
          </div>
        );
    }
  };

  return (
    <header className="h-14 bg-sidebar border-b border-black flex items-center justify-between px-4 select-none">
      <div className="flex items-center gap-6">
        <div className="flex items-center gap-2 text-white font-bold text-lg tracking-tight">
          <div className="bg-accent p-1.5 rounded-md">
            <FileCode className="w-5 h-5 text-white" />
          </div>
          <span>PL/0 IDE</span>
        </div>

        <div className="h-6 w-px bg-gray-600 mx-2"></div>

        <div className="flex items-center gap-3">
          <div className="relative group">
            <select
              className="appearance-none bg-gray-800 text-gray-200 text-sm rounded border border-gray-600 pl-3 pr-8 py-1.5 focus:outline-none focus:border-accent hover:border-gray-500 transition-colors cursor-pointer w-48 truncate"
              value={selectedFile}
              onChange={(e) => onSelectFile(e.target.value)}
              disabled={status === IdeStatus.RUNNING}
            >
              <option value="">-- 加载文件 --</option>
              {files.map((f) => (
                <option key={f} value={f}>
                  {f}
                </option>
              ))}
            </select>
            <div className="absolute inset-y-0 right-0 flex items-center px-2 pointer-events-none">
              <svg className="w-4 h-4 text-gray-400" fill="none" stroke="currentColor" viewBox="0 0 24 24"><path strokeLinecap="round" strokeLinejoin="round" strokeWidth="2" d="M19 9l-7 7-7-7"></path></svg>
            </div>
          </div>

          <button
            onClick={onRefreshFiles}
            title="Refresh file list"
            className="p-1.5 text-gray-400 hover:text-white hover:bg-gray-700 rounded transition-all"
          >
            <RefreshCw className="w-4 h-4" />
          </button>
        </div>
      </div>

      <div className="flex items-center gap-6">
        {getStatusBadge()}

        <button
          onClick={onRun}
          disabled={status === IdeStatus.RUNNING}
          className={`
            flex items-center gap-2 px-4 py-1.5 rounded font-medium text-sm transition-all shadow-lg
            ${status === IdeStatus.RUNNING
              ? 'bg-gray-600 text-gray-400 cursor-not-allowed'
              : 'bg-green-600 hover:bg-green-500 text-white hover:shadow-green-900/50 active:transform active:scale-95'}
          `}
        >
          <Play className="w-4 h-4 fill-current" />
          运行代码
        </button>
      </div>
    </header>
  );
};

export default Header;

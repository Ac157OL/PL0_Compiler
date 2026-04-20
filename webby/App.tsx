import React, { useState, useEffect, useCallback } from 'react';
import Editor from '@monaco-editor/react';
import Header from './components/Header';
import Console from './components/Console';
import { fetchFiles, fetchFileContent, runCode } from './services/api';
import { IdeStatus, DEFAULT_CODE } from './types';

const App: React.FC = () => {
  const [code, setCode] = useState<string>(DEFAULT_CODE);
  const [compileOutput, setCompileOutput] = useState<string>('');
  const [runtimeOutput, setRuntimeOutput] = useState<string>('');
  const [files, setFiles] = useState<string[]>([]);
  const [selectedFile, setSelectedFile] = useState<string>('');
  const [status, setStatus] = useState<IdeStatus>(IdeStatus.IDLE);

  // Initial load
  useEffect(() => {
    loadFiles();
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  const loadFiles = async () => {
    try {
      const fileList = await fetchFiles();
      setFiles(fileList);
    } catch (err) {
      setRuntimeOutput(prev => prev + `\n[系统] 加载文件列表错误: ${(err as Error).message}`);
    }
  };

  const handleFileSelect = async (filename: string) => {
    setSelectedFile(filename);
    if (!filename) return;

    try {
      const content = await fetchFileContent(filename);
      setCode(content);
      setRuntimeOutput(prev => prev + `\n[系统] 已加载文件: ${filename}`);
    } catch (err) {
      setRuntimeOutput(prev => prev + `\n[系统] 加载文件错误: ${(err as Error).message}`);
    }
  };

  const handleRun = async () => {
    if (!code.trim()) return;

    setStatus(IdeStatus.RUNNING);
    setCompileOutput('>>> 正在编译...\n');
    setRuntimeOutput('>>> 等待编译完成...\n');

    try {
      const result = await runCode(code);

      if (!result.success) {
        setStatus(IdeStatus.ERROR);
        setCompileOutput(result.compileOutput || '编译过程中出现错误');
        setRuntimeOutput(`[错误]: ${result.phase || '未知阶段'}执行失败\n${result.output || ''}`);
      } else {
        setStatus(IdeStatus.SUCCESS);
        setCompileOutput(result.compileOutput || '编译成功');
        setRuntimeOutput(result.runtimeOutput || '执行完成（无输出）');
      }

    } catch (err) {
      setStatus(IdeStatus.ERROR);
      setCompileOutput('');
      setRuntimeOutput(`[致命错误] ${(err as Error).message}`);
    }
  };

  // Memoized change handler for editor
  const handleEditorChange = useCallback((value: string | undefined) => {
    setCode(value || '');
  }, []);

  return (
    <div className="flex flex-col h-screen bg-editor text-gray-300">
      <Header
        files={files}
        selectedFile={selectedFile}
        status={status}
        onSelectFile={handleFileSelect}
        onRun={handleRun}
        onRefreshFiles={loadFiles}
      />

      <div className="flex flex-1 overflow-hidden">
        {/* Editor Pane (Left) */}
        <div className="flex-1 min-w-0 relative">
          <Editor
            height="100%"
            defaultLanguage="pascal" // Pascal is closest to PL/0
            theme="vs-dark"
            value={code}
            onChange={handleEditorChange}
            options={{
              minimap: { enabled: false },
              fontSize: 14,
              fontFamily: "'Fira Code', 'Menlo', 'Monaco', 'Courier New', monospace",
              scrollBeyondLastLine: false,
              automaticLayout: true,
              tabSize: 2,
              padding: { top: 16 }
            }}
          />
        </div>

        {/* Resizable Divider Visual (Mock) */}
        <div className="w-1 bg-black hover:bg-accent cursor-col-resize hidden md:block opacity-50 transition-colors" />

        {/* Console Pane (Right) */}
        <div className="flex-1 min-w-0 md:max-w-[60%] xl:max-w-[50%] border-l border-black shadow-2xl z-10">
          <Console compileOutput={compileOutput} runtimeOutput={runtimeOutput} />
        </div>
      </div>
    </div>
  );
};

export default App;

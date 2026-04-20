import React, { useEffect, useRef } from 'react';

interface ConsoleProps {
  compileOutput: string;
  runtimeOutput: string;
}

const Console: React.FC<ConsoleProps> = ({ compileOutput, runtimeOutput }) => {
  const compileBottomRef = useRef<HTMLDivElement>(null);
  const runtimeBottomRef = useRef<HTMLDivElement>(null);

  // Auto-scroll to bottom when output changes
  useEffect(() => {
    compileBottomRef.current?.scrollIntoView({ behavior: 'smooth' });
  }, [compileOutput]);

  useEffect(() => {
    runtimeBottomRef.current?.scrollIntoView({ behavior: 'smooth' });
  }, [runtimeOutput]);

  return (
    <div className="flex flex-row h-full bg-terminal border-l border-black overflow-hidden">
      {/* 编译输出窗口 */}
      <div className="flex-1 flex flex-col border-r border-black min-w-0">
        <div className="bg-gray-800 px-4 py-2 text-xs font-bold text-gray-400 uppercase tracking-wider flex justify-between items-center border-b border-black">
          <span>编译输出</span>
          <span className="text-gray-600">pl0 编译器</span>
        </div>

        <div className="flex-1 p-4 overflow-y-auto overflow-x-hidden font-mono text-sm leading-relaxed">
          {compileOutput ? (
            <pre className="whitespace-pre-wrap break-words text-green-400">
              {compileOutput}
            </pre>
          ) : (
            <div className="text-gray-500 italic mt-10 text-center select-none">
              <p>等待编译...</p>
              <p className="text-xs mt-2">点击"运行代码"按钮开始编译</p>
            </div>
          )}
          <div ref={compileBottomRef} />
        </div>
      </div>

      {/* 运行输出窗口 */}
      <div className="flex-1 flex flex-col min-w-0">
        <div className="bg-gray-800 px-4 py-2 text-xs font-bold text-gray-400 uppercase tracking-wider flex justify-between items-center border-b border-black">
          <span>运行输出</span>
          <span className="text-gray-600">解释器</span>
        </div>

        <div className="flex-1 p-4 overflow-y-auto overflow-x-hidden font-mono text-sm leading-relaxed">
          {runtimeOutput ? (
            <pre className="whitespace-pre-wrap break-words text-cyan-400">
              {runtimeOutput}
            </pre>
          ) : (
            <div className="text-gray-500 italic mt-10 text-center select-none">
              <p>等待执行...</p>
              <p className="text-xs mt-2">编译成功后将自动运行</p>
            </div>
          )}
          <div ref={runtimeBottomRef} />
        </div>
      </div>
    </div>
  );
};

export default Console;

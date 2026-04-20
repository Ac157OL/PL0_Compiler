import express from 'express';
import cors from 'cors';
import { exec } from 'child_process';
import fs from 'fs';
import path from 'path';
import { v4 as uuidv4 } from 'uuid';

const app = express();
app.use(cors());
app.use(express.json({ limit: '10mb' }));

// PL/0 编译器和解释器路径
const C_PROJECT_PATH = '../pl0';

// API 1: 获取示例文件列表
app.get('/api/files', (req, res) => {
    fs.readdir(C_PROJECT_PATH, (err, files) => {
        if (err) {
            console.error('Error reading directory:', err);
            return res.status(500).json({ error: 'Cannot read directory' });
        }
        const pl0Files = files.filter(f => f.endsWith('.pl0'));
        res.json(pl0Files);
    });
});

// API 2: 读取特定文件内容
app.get('/api/files/:name', (req, res) => {
    const fileName = req.params.name;
    const filePath = path.join(C_PROJECT_PATH, fileName);

    if (!fs.existsSync(filePath)) {
        return res.status(404).json({ error: 'File not found' });
    }

    try {
        const content = fs.readFileSync(filePath, 'utf-8');
        res.json({ content });
    } catch (err) {
        console.error('Error reading file:', err);
        res.status(500).json({ error: 'Cannot read file' });
    }
});

// API 3: 编译并运行
app.post('/api/run', async (req, res) => {
    const { code } = req.body;

    if (!code || typeof code !== 'string') {
        return res.status(400).json({
            success: false,
            phase: 'Validation',
            output: 'No code provided'
        });
    }

    const jobId = uuidv4();
    const sourceFileName = `web_job_${jobId}.pl0`;
    const binFileName = `web_job_${jobId}_bin.txt`;
    const outFileName = `web_job_${jobId}.out`;

    const sourcePath = path.join(C_PROJECT_PATH, sourceFileName);
    const binPath = path.join(C_PROJECT_PATH, binFileName);
    const outPath = path.join(C_PROJECT_PATH, outFileName);

    try {
        // 1. 写入源代码到临时文件
        fs.writeFileSync(sourcePath, code, 'utf-8');

        // 2. 编译
        const cmdCompile = `echo "${sourceFileName}" | ./pl0`;

        exec(cmdCompile, { cwd: C_PROJECT_PATH, timeout: 10000 }, (error, stdout, stderr) => {
            const compileOutput = stdout + stderr;

            if (error || !fs.existsSync(binPath)) {
                // 编译失败，清理文件
                cleanupFiles([sourcePath, binPath, outPath]);

                return res.json({
                    success: false,
                    phase: 'Compilation',
                    output: compileOutput || 'Compilation failed'
                });
            }

            // 3. 编译成功，运行解释器
            const cmdRun = `./interpreter ${binFileName}`;

            exec(cmdRun, { cwd: C_PROJECT_PATH, timeout: 10000 }, (runErr, runStdout, runStderr) => {
                const runtimeOutput = runStdout + runStderr;

                // 清理临时文件
                cleanupFiles([sourcePath, binPath, outPath]);

                if (runErr) {
                    return res.json({
                        success: false,
                        phase: 'Runtime',
                        output: runtimeOutput || 'Runtime error occurred'
                    });
                }

                res.json({
                    success: true,
                    compileOutput: compileOutput,
                    runtimeOutput: runtimeOutput
                });
            });
        });
    } catch (err) {
        console.error('Server error:', err);
        cleanupFiles([sourcePath, binPath, outPath]);
        res.status(500).json({
            success: false,
            phase: 'Server',
            output: 'Internal server error'
        });
    }
});

// 清理临时文件的辅助函数
function cleanupFiles(files: string[]) {
    files.forEach(file => {
        try {
            if (fs.existsSync(file)) {
                fs.unlinkSync(file);
            }
        } catch (err) {
            console.error(`Failed to delete ${file}:`, err);
        }
    });
}

const PORT = process.env.PORT || 3000;
app.listen(PORT, () => {
    console.log(`PL/0 Web IDE Server running on http://localhost:${PORT}`);
    console.log(`C Project Path: ${C_PROJECT_PATH}`);
});

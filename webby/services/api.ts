import axios from 'axios';
import { CompileResult } from '../types';

// Assuming the backend runs on port 3000 as per the user's plan
const API_BASE_URL = 'http://localhost:3000/api';

const api = axios.create({
  baseURL: API_BASE_URL,
  timeout: 10000,
});

export const fetchFiles = async (): Promise<string[]> => {
  try {
    const response = await api.get<string[]>('/files');
    return response.data;
  } catch (error) {
    console.error('Failed to fetch files:', error);
    throw new Error('Could not load file list from server.');
  }
};

export const fetchFileContent = async (filename: string): Promise<string> => {
  try {
    const response = await api.get<{ content: string }>(`/files/${filename}`);
    return response.data.content;
  } catch (error) {
    console.error(`Failed to fetch content for ${filename}:`, error);
    throw new Error(`Could not load content for ${filename}.`);
  }
};

export const runCode = async (code: string): Promise<CompileResult> => {
  try {
    const response = await api.post<CompileResult>('/run', { code });
    return response.data;
  } catch (error) {
    console.error('Failed to execute code:', error);
    // Return a synthetic error result if the network request fails entirely
    return {
      success: false,
      phase: 'Compilation',
      output: 'Network Error: Could not connect to the PL/0 backend service.\nPlease ensure the Node.js server is running on port 3000.',
    };
  }
};

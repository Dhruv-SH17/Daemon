// Lets the Claude desktop app read the lessons and your progress, over MCP. Claude starts this itself:
// "npm run connect-claude" tells it how. It can't change anything, and the site doesn't need to be running.
// Only MCP messages may go to stdout. Anything else goes to stderr, which Claude keeps in its log.
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { McpServer } from '@modelcontextprotocol/server';
import { serveStdio } from '@modelcontextprotocol/server/stdio';
import { z } from 'zod';
import { createTools, INSTRUCTIONS } from '../lib/mcp.js';

const root = path.join(path.dirname(fileURLToPath(import.meta.url)), '..');
const dataDir = path.resolve(process.env.DATA_DIR || path.join(root, 'data'));
const tools = createTools({ root, dataDir });

serveStdio(() => {
  const server = new McpServer({ name: 'daemon', title: 'Daemon', version: '1.0.0' }, { instructions: INSTRUCTIONS });
  for (const { name, title, description, input, run } of tools) {
    server.registerTool(name, {
      title, description, inputSchema: z.object(input),
      annotations: { title, readOnlyHint: true, destructiveHint: false, idempotentHint: true, openWorldHint: false },
    }, async (args) => {
      try {
        return { content: [{ type: 'text', text: await run(args) }] };
      } catch (e) {
        return { content: [{ type: 'text', text: e.message }], isError: true };
      }
    });
  }
  return server;
}, { onerror: (e) => console.error(e.message) });

import test from 'node:test';
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { mkdirSync, mkdtempSync, rmSync, writeFileSync, readFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { publish } from '@semantic-release/github';
import { githubDraft, verifyCandidate } from '../scripts/release.mjs';

function temporary(t) {
  const dir = mkdtempSync(join(tmpdir(), 'timer-test-'));
  t.after(() => rmSync(dir, { recursive: true, force: true }));
  return dir;
}

test('dry run against an annotated baseline: docs, fix, feature and breaking change', t => {
  const cwd = temporary(t);
  const env = { PATH: process.env.PATH, HOME: cwd, GITHUB_OUTPUT: join(cwd, 'output') };
  const git = (...args) => execFileSync('git', args, { cwd, env, encoding: 'utf8' }).trim();
  git('init', '-q', '-b', 'main');
  git('config', 'user.name', 'Test');
  git('config', 'user.email', 'test@example.invalid');
  const commit = message => git('commit', '-q', '--allow-empty', '-m', message);
  commit('initial');
  git('tag', '-a', 'v1.0.0', '-m', 'baseline');
  for (const [message, version] of [['docs: guide', ''], ['fix: timer icon', '1.0.1'],
    ['feat: new option', '1.1.0'], ['feat!: incompatible option', '2.0.0']]) {
    commit(message);
    writeFileSync(env.GITHUB_OUTPUT, '');
    execFileSync(process.execPath, [fileURLToPath(new URL('../scripts/release.mjs', import.meta.url)), 'plan'],
      { cwd, env, stdio: 'pipe' });
    assert.equal(readFileSync(env.GITHUB_OUTPUT, 'utf8'), version ? `version=${version}\n` : '');
    assert.equal(git('tag'), 'v1.0.0');
  }
});

test('only the approved main commit, version, EXE and Windows checksum can pass', t => {
  const dir = temporary(t);
  const hash = 'ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad';
  const next = { gitHead: 'a'.repeat(40), version: '1.0.1', gitTag: 'v1.0.1' };
  const env = { GITHUB_REPOSITORY: 'max5800/Simple-Shutdown-Timer', GITHUB_REF: 'refs/heads/main',
    GITHUB_EVENT_NAME: 'workflow_dispatch', GITHUB_RUN_ATTEMPT: '1', GITHUB_SHA: next.gitHead,
    APPROVED_COMMIT: next.gitHead, APPROVED_VERSION: next.version, APPROVED_SHA256: hash };
  writeFileSync(join(dir, 'SimpleShutdownTimer.exe'), 'abc');
  writeFileSync(join(dir, 'SHA256SUMS'), `${hash}  SimpleShutdownTimer.exe\r\n`);
  verifyCandidate(env, next, dir);
  for (const key of Object.keys(env)) assert.throws(() => verifyCandidate({ ...env, [key]: 'wrong' }, next, dir));
  assert.throws(() => verifyCandidate(env, { ...next, version: '1.0.2' }, dir));
  writeFileSync(join(dir, 'SimpleShutdownTimer.exe'), 'changed');
  assert.throws(() => verifyCandidate(env, next, dir));
  writeFileSync(join(dir, 'SimpleShutdownTimer.exe'), 'abc');
  writeFileSync(join(dir, 'SHA256SUMS'), 'invalid');
  assert.throws(() => verifyCandidate(env, next, dir));
});

test('GitHub plugin creates a draft with exactly two assets and never publishes it', async t => {
  const cwd = temporary(t);
  mkdirSync(join(cwd, 'dist'));
  const names = ['SHA256SUMS', 'SimpleShutdownTimer.exe'];
  for (const name of names) writeFileSync(join(cwd, 'dist', name), name);
  const uploaded = [];
  const repositoryUrl = 'https://github.com/max5800/Simple-Shutdown-Timer.git';
  class MockClient {
    async request(route, args) {
      if (route === 'GET /repos/{owner}/{repo}') return { data: { clone_url: repositoryUrl } };
      if (route === 'POST /repos/{owner}/{repo}/releases') {
        assert.equal(args.draft, true);
        assert.equal(args.tag_name, 'v1.0.1');
        return { data: { id: 42, upload_url: 'https://example.invalid/upload' } };
      }
      assert.equal(route.method, 'POST');
      assert.equal(route.url, 'https://example.invalid/upload');
      assert.equal(route.data.toString(), route.name);
      uploaded.push(route.name);
      return { data: {} };
    }
  }
  const result = await publish(githubDraft, {
    cwd, options: { repositoryUrl }, env: { GITHUB_TOKEN: 'fixture', GITHUB_ACTION: 'test' },
    logger: { log() {} }, branch: { type: 'release', name: 'main', main: true },
    nextRelease: { name: 'v1.0.1', gitTag: 'v1.0.1', notes: 'Fix the icon.' },
  }, { Octokit: MockClient });
  assert.equal(result.id, 42);
  assert.deepEqual(uploaded.sort(), names);
});

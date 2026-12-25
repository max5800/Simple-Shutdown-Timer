import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { appendFileSync, readFileSync, readdirSync } from 'node:fs';
import { pathToFileURL } from 'node:url';
import semanticRelease from 'semantic-release';
import { generateNotes } from '@semantic-release/release-notes-generator';
import { verifyConditions, publish } from '@semantic-release/github';

const repository = 'max5800/Simple-Shutdown-Timer';
const repositoryUrl = `https://github.com/${repository}.git`;
const exe = 'SimpleShutdownTimer.exe';
const preset = 'conventionalcommits';
export const githubDraft = { draftRelease: true, assets: [`dist/${exe}`, 'dist/SHA256SUMS'] };
const git = (...args) => execFileSync('git', args, { encoding: 'utf8' }).trim();

// Called again inside semantic-release before it creates any tag.
export function verifyCandidate(env, nextRelease, dir = 'dist') {
  if (env.GITHUB_REPOSITORY !== repository || env.GITHUB_REF !== 'refs/heads/main' ||
      env.GITHUB_EVENT_NAME !== 'workflow_dispatch' || env.GITHUB_RUN_ATTEMPT !== '1' ||
      !/^[0-9a-f]{40}$/.test(env.APPROVED_COMMIT) || env.APPROVED_COMMIT !== env.GITHUB_SHA ||
      nextRelease.gitHead !== env.APPROVED_COMMIT || nextRelease.version !== env.APPROVED_VERSION ||
      nextRelease.gitTag !== `v${env.APPROVED_VERSION}`) throw Error('Release approval mismatch');
  const files = readdirSync(dir, { withFileTypes: true });
  if (files.length !== 2 || !files.every(f => f.isFile())) throw Error('Unexpected release files');
  const hash = createHash('sha256').update(readFileSync(`${dir}/${exe}`)).digest('hex');
  if (hash !== env.APPROVED_SHA256 ||
      !readFileSync(`${dir}/SHA256SUMS`).equals(Buffer.from(`${hash}  ${exe}\r\n`))) {
    throw Error('Unapproved executable or checksum');
  }
}

function options(draft, env = process.env) {
  const plugins = [
    ['@semantic-release/commit-analyzer', { preset, releaseRules: [
      { breaking: true, release: 'major' }, { type: 'refactor', release: 'patch' },
    ] }],
    { generateNotes: (_, context) => generateNotes({ preset, presetConfig: { types: [
      { type: 'feat', section: 'Features' }, { type: 'fix', section: 'Fixes' },
      { type: 'perf', section: 'Performance' }, { type: 'refactor', section: 'Refactoring' },
    ] } }, { ...context, options: { ...context.options, repositoryUrl } }) },
  ];
  if (draft) {
    plugins.push({
      verifyConditions: (_, ctx) => verifyConditions(githubDraft, ctx),
      verifyRelease: (_, { nextRelease }) => {
        verifyCandidate(env, nextRelease);
        if (git('ls-remote', '--exit-code', repositoryUrl, 'refs/heads/main').split('\t')[0] !== env.GITHUB_SHA) {
          throw Error('main moved; review a new candidate');
        }
      },
      publish: (_, ctx) => publish(githubDraft, ctx),
    });
  }
  // Even a dry run probes push access. Use only the checkout for this probe.
  return { branches: ['main'], tagFormat: 'v${version}', plugins, dryRun: !draft,
    repositoryUrl: draft ? repositoryUrl : pathToFileURL(process.cwd()).href };
}

if (import.meta.main) {
  const mode = process.argv[2];
  if (!['plan', 'draft'].includes(mode)) throw Error('Expected plan or draft');
  const env = process.env;
  const draft = mode === 'draft';
  if (git('branch', '--show-current') !== 'main' || git('rev-parse', '--is-shallow-repository') !== 'false' ||
      !git('tag', '--merged', 'HEAD', '--list', 'v1.0.0')) throw Error('Need complete main history from v1.0.0');
  if (draft) verifyCandidate(env, { gitHead: git('rev-parse', 'HEAD'), version: env.APPROVED_VERSION,
    gitTag: `v${env.APPROVED_VERSION}` });
  const result = await semanticRelease(options(draft));
  const version = result?.nextRelease?.version;
  if (draft && !result?.releases?.[0]?.id) throw Error('No draft created; inspect tags and releases');
  if (!draft && env.GITHUB_EVENT_NAME === 'workflow_dispatch' &&
      (!version || version !== env.APPROVED_VERSION || env.GITHUB_SHA !== env.APPROVED_COMMIT ||
       !/^[0-9a-f]{64}$/.test(env.APPROVED_SHA256))) throw Error('Missing or outdated approval');
  if (!draft && env.GITHUB_OUTPUT && version) appendFileSync(env.GITHUB_OUTPUT, `version=${version}\n`);
}

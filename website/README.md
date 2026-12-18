# Engineering Brain website

Write notes in the repository's domain folders, not in `website/`. The VitePress site generates its catalog, folder indexes, reading order, rendered pages and Pagefind search index from those files. No registration or frontmatter is required.

## Run locally

Use Node.js 24, npm and a Git checkout. From the repository root:

```bash
cd website
npm ci
npm run docs:dev
```

Open the URL printed by VitePress, normally `http://localhost:5173/`. Theme changes use Vite's live reload. **Restart `docs:dev` after changing source notes or assets** to refresh the snapshot, including search. Do not run development and production builds concurrently in one checkout.

```bash
npm run docs:build
npm run docs:preview
```

The production build regenerates the snapshot, builds static HTML and checks local links and fragments. Run `npm run verify` to repeat just the output check. To serve at another prefix, export `SITE_BASE` with leading and trailing slashes before running the commands, for example `export SITE_BASE=/Learning-Notebooks/`. Cloudflare Pages and local development default to `/`.

## Add and maintain notes

- Use lowercase kebab-case paths and zero-padded numbers for ordered material. Folder names become categories and sidebar groups. A folder's `README.md` is its landing page; otherwise the build creates a listing. The first H1 supplies the title, falling back to the filename. Empty notes retain a searchable placeholder.
- Use normal relative Markdown links and GitHub heading fragments. Keep images and PDFs in `assets/` alongside their notes. Use fenced `mermaid` blocks, dollar or bracket TeX delimiters, and language-tagged code fences. Arbitrary HTML and Vue expressions are not executed.
- The build reports unavailable source targets separately from broken output links. Missing targets are shown without a working hyperlink, not invented pages. Restore the destination or fix the original reference when appropriate. Duplicate normalized routes fail the build.
- Select **Search** in the navbar or on the homepage. Pagefind loads on demand and searches locally. Diagrams load near the viewport. Select **Fullscreen** to zoom or fit, and press **Escape** to return. Unparseable diagrams and formulas fall back to source text.

### Browsing and reading

- Switch between grid and list on the homepage or Books shelf. These views are saved independently on this browser. New top-level folders get a fallback icon and description without registration.
- Use the density icon in the desktop Explorer for compact rows. Numbered lessons show sequence badges without changing titles or URLs. Select the arrow beside a breadcrumb to browse its children.
- For a Mermaid block, choose **Source** to inspect or copy the original text. **Fullscreen** offers width and height fitting, zoom, pan, and SVG or PNG download.

### Standalone HTML books

Choose **Books** in the navbar to filter folders and chapters. Each deck opens in a separate tab. Add trusted `.html` or `.htm` pages under `books-page/<book name>/` and keep related images, CSS and JavaScript alongside them. The build uses HTML titles, sorts numbered chapters naturally and preserves relative paths. Files referencing a missing local `common.css` or `common.js` use the shared copy at the collection root. Missing illustrations are reported and hidden in the published copy only.

To supply a cover, add `cover.png`, `cover.jpg`, `cover.webp` or `cover.avif` inside a book folder or its `assets/` directory. Otherwise the shelf uses the first available local chapter illustration or renders a title cover.

These pages execute JavaScript on the site origin. Only publish trusted content that you have permission to share. Do not put private files in a public book folder.

### Publication boundary

The generator considers tracked and non-ignored untracked files below top-level directories. CI only sees committed files. The root README is replaced by the library homepage. Hidden and underscore-prefixed paths, maintenance and website directories, agent instructions, personal career records, private paths and symlinks are excluded. Only referenced eligible media, PDFs and eligible C++ labs are copied alongside the site runtime.

**Treat new domain folders as public by default.** Use a `private/` directory, a `.private.md` suffix, or YAML `private: true` or `publish: false` on a note to opt out. Place private attachments under a private directory too. Exclusion from Pages does not hide anything in Git or redact text in a public note. Review `scripts/sync-docs.mjs` before adding another category of sensitive content.

## Implementation

| Location | Responsibility |
| :--- | :--- |
| `scripts/sync-docs.mjs` | Discover the tree, map links and assets, render Markdown with Highlight.js and KaTeX, and emit VitePress route metadata. |
| `scripts/verify.mjs` | Verify the built route set, local references, assets and fragments. |
| `src/.vitepress/config.ts` | Configure Pages base, shared metadata, navigation and the development snapshot handler. |
| `src/.vitepress/theme/` | Extend the default Vue theme with the library, search, breadcrumbs, note reader and lazy diagrams. |

Markdown is rendered once into `.generated/`. Pagefind indexes those articles without navigation noise. VitePress embeds each article in its static HTML; the reader reuses that HTML during client navigation instead of shipping a second copy in JavaScript. The build recreates `.generated/`, `src/docs/`, `src/public/` and `src/.vitepress/catalog.json`. Never edit or commit generated files. Keep the lockfile committed.

## Deploy to Cloudflare Pages

[GitHub Actions](../.github/workflows/deploy-docs.yml) is the only publisher. It installs the locked dependencies, runs `npm run docs:build` including verification, then deploys `website/src/.vitepress/dist/` using Wrangler. Cloudflare hosts the output; it does not build from Git.

### One-time setup

1. Create a Cloudflare Pages **Direct Upload** project named `engineering-brain` with production branch `master`. Do **not** connect the Git repository to Cloudflare. You can create the empty project from a terminal with Node 24:

   ```bash
   npx wrangler@4.176.0 login
   npx wrangler@4.176.0 pages project create engineering-brain --production-branch master
   ```

   If you already have a Direct Upload project, confirm the project name and production branch match the workflow. If you choose a different name, change `--project-name` in the workflow. Cloudflare may assign a different `pages.dev` hostname.
2. Create a Cloudflare API token with **Account → Cloudflare Pages → Edit**, restricted to the target account. Copy the **Account ID** from the Cloudflare dashboard, not the Zone ID.
3. In GitHub, go to **Settings → Environments**, create `cloudflare-pages`, restrict deployments to `master`, and add two environment secrets: `CLOUDFLARE_API_TOKEN` and `CLOUDFLARE_ACCOUNT_ID`. Repository Actions secrets also work. Never put either value into the site source, a `VITE_` variable or a workflow file.
4. Push the workflow and website changes to `master`, or run **Deploy Engineering Brain to Cloudflare Pages** manually with `master` selected. Open the deployment URL from the Actions run and confirm it is marked **Production** in Pages. Use the stable project URL from Cloudflare for sharing.

Every push to `master` covers new content directories automatically. Verify a direct `/docs/` link, search, diagrams and a standalone chapter under `/books/`. This workflow no longer updates GitHub Pages. If an older GitHub Pages site is still live, keep it until Cloudflare is verified and then unpublish it or arrange redirects separately. No branch-based publishing or Jekyll is needed.

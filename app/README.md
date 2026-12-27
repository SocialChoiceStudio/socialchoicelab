# Hosted MVP app

A Shiny for Python app implementing the single nontechnical-user workflow
described in
[docs/architecture/nontechnical_mvp_design.md](../docs/architecture/nontechnical_mvp_design.md).
See [docs/architecture/hosted_mvp_design.md](../docs/architecture/hosted_mvp_design.md)
for what has and has not been verified, including deployment status.

## Run locally (development)

Requires the `scs_api` C library already built (see
`docs/development/setup_checklist.md`) and the `socialchoicelab` Python
package installed from `../python/`.

```bash
pip install -r requirements.txt
export SCS_LIB_PATH=../build
export DYLD_LIBRARY_PATH=../build   # Linux: LD_LIBRARY_PATH
shiny run --reload app.py
```

Open the URL `shiny run` prints (typically `http://127.0.0.1:8000`).

## Run in a container

From the repository root:

```bash
docker build -f app/Dockerfile -t socialchoicelab-mvp .
docker run --rm -p 8000:8000 socialchoicelab-mvp
```

The GitHub checks build this image on every upload, run one calculation
inside it and load the app's page (job "App container" in
`.github/workflows/ci.yml`). The container runs the app as an ordinary
account, not as root. The `.dockerignore` file at the repository root sends
only the paths the `Dockerfile` copies to the build.

## Tests

```bash
pytest tests/
```

These are smoke tests for request-building and scenario-filtering logic.
The GitHub checks run them in the Python job, and `scripts/check-bindings.sh`
runs them locally; both need the `shiny` package from `requirements.txt`.
They do not start a server or browser; see `hosted_mvp_design.md` for the
manual browser verification already performed.

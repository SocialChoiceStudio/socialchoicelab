# Dockerfile for the hosted Shiny for Python MVP app.
#
# This is a local-first container: it builds the C++ core, installs the
# Python bindings, and serves the app on port 8000. The GitHub checks build
# it and start it on every upload (job "App container" in
# .github/workflows/ci.yml). It has not been pushed to or validated against
# a specific cloud host; see docs/architecture/hosted_mvp_design.md for what
# remains before a public deployment.
#
# Build and run from the repository root:
#   docker build -f app/Dockerfile -t socialchoicelab-mvp .
#   docker run --rm -p 8000:8000 socialchoicelab-mvp
#
# The .dockerignore file at the repository root sends only the paths this
# file copies to the build. A new COPY of another top-level path needs a
# line there too.

FROM debian:bookworm-slim AS build

# ca-certificates: CMake downloads googletest and Eigen with git over
# https, and git refuses the connection without the certificate list.
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential cmake git ca-certificates \
        libcgal-dev libgmp-dev libmpfr-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY CMakeLists.txt ./
COPY include/ include/
COPY src/ src/
# CMakeLists.txt names the test sources, and CMake checks that every named
# source exists when it configures, so tests/ must be present even though
# only the scs_api library is built here.
COPY tests/ tests/

RUN cmake -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build --target scs_api -j"$(nproc)"

FROM python:3.11-slim

# Run-time libraries only. CGAL is header-only, so the shared library needs
# GMP (C and C++ parts) and MPFR, not the CGAL development package.
RUN apt-get update && apt-get install -y --no-install-recommends \
        libgmp10 libgmpxx4ldbl libmpfr6 \
    && rm -rf /var/lib/apt/lists/*

# The C API shared library built above.
COPY --from=build /src/build/libscs_api.* /opt/socialchoicelab/lib/
ENV SCS_LIB_PATH=/opt/socialchoicelab/lib
ENV LD_LIBRARY_PATH=/opt/socialchoicelab/lib

WORKDIR /app
COPY python/ /opt/socialchoicelab/python/
RUN pip install --no-cache-dir /opt/socialchoicelab/python/

COPY app/requirements.txt ./
RUN pip install --no-cache-dir -r requirements.txt

COPY app/app.py ./

# The app runs as an ordinary account, not as root.
RUN useradd --create-home --uid 10001 appuser
USER appuser

EXPOSE 8000
CMD ["python3", "-m", "shiny", "run", "--host", "0.0.0.0", "--port", "8000", "app.py"]

# Raytracer

High-performance ray tracer project. This repo was reconstructed from an uploaded archive.

## Project Tree (preview)

```
├── Makefile
├── parser.cpp
├── parser.h
├── ppm.cpp
├── ppm.h
├── raytracer.cpp
├── raytracer.tar.gz
├── tinyxml2.cpp
└── tinyxml2.h
```

## Getting Started

Clone and build on your machine.

### Build (Make)
```bash
make
```

## Repo Setup

1. Initialize Git (once):
   ```bash
   git init
   git add .
   git commit -m "Initial commit: Raytracer"
   ```

2. Create a GitHub repo **(web or CLI)**:
   - **Web**: Create a new repo on GitHub, **without** initializing with README.
   - **CLI (recommended)** using GitHub CLI:
     ```bash
     gh repo create YOUR_USERNAME/raytracer --public --source=. --remote=origin --push
     ```

3. If you created the repo via web, connect and push:
   ```bash
   git branch -M main
   git remote add origin https://github.com/YOUR_USERNAME/YOUR_REPO_NAME.git
   git push -u origin main
   ```

## License

Choose a license (MIT recommended for open source) and add `LICENSE`.

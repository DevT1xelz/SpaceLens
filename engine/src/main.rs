use ignore::{WalkBuilder, WalkState};
use rayon::prelude::*;
use serde::Serialize;
use serde_json::{json, Value};
use std::cmp::Reverse;
use std::collections::{BinaryHeap, HashMap};
use std::env;
use std::fs::File;
use std::io::{BufReader, Read, Write};
use std::path::{Component, Path, PathBuf};
use std::sync::atomic::{AtomicU64, Ordering};
use std::sync::{Arc, Mutex};
use std::time::Instant;

type FileHeap = BinaryHeap<Reverse<(u64, String, String)>>;
type LargeHeap = BinaryHeap<Reverse<(u64, String, String, String)>>;

#[derive(Default)]
struct CategoryStat {
    bytes: u64,
    files: u64,
    examples: FileHeap,
}

#[derive(Default)]
struct ScanState {
    bytes: u64,
    files: u64,
    dirs: u64,
    skipped: u64,
    categories: HashMap<String, CategoryStat>,
    top_directories: HashMap<String, u64>,
    top_files: LargeHeap,
    duplicate_candidates: HashMap<u64, Vec<String>>,
}

struct WorkerAccumulator {
    shared: Arc<Mutex<ScanState>>,
    local: ScanState,
}

impl Drop for WorkerAccumulator {
    fn drop(&mut self) {
        let mut shared = self.shared.lock().unwrap_or_else(|poisoned| poisoned.into_inner());
        shared.bytes = shared.bytes.saturating_add(self.local.bytes);
        shared.files = shared.files.saturating_add(self.local.files);
        shared.dirs = shared.dirs.saturating_add(self.local.dirs);
        shared.skipped = shared.skipped.saturating_add(self.local.skipped);

        for (id, mut source) in self.local.categories.drain() {
            let target = shared.categories.entry(id).or_default();
            target.bytes = target.bytes.saturating_add(source.bytes);
            target.files = target.files.saturating_add(source.files);
            while let Some(Reverse(item)) = source.examples.pop() {
                insert_example(&mut target.examples, item, 120);
            }
        }

        for (name, size) in self.local.top_directories.drain() {
            let target = shared.top_directories.entry(name).or_default();
            *target = target.saturating_add(size);
        }

        while let Some(Reverse(item)) = self.local.top_files.pop() {
            insert_file(&mut shared.top_files, item, 1200);
        }

        for (size, paths) in self.local.duplicate_candidates.drain() {
            shared.duplicate_candidates.entry(size).or_default().extend(paths);
        }
    }
}

#[derive(Serialize)]
struct DuplicateGroup {
    size: u64,
    hash: String,
    files: Vec<String>,
}

fn emit(value: Value) {
    println!("{}", value);
    let _ = std::io::stdout().flush();
}

fn classify(path: &Path) -> &'static str {
    let parts: Vec<String> = path
        .components()
        .map(|part| part.as_os_str().to_string_lossy().to_lowercase())
        .collect();
    let contains = |names: &[&str]| parts.iter().any(|part| names.contains(&part.as_str()));
    let file_name = path
        .file_name()
        .map(|name| name.to_string_lossy().to_lowercase())
        .unwrap_or_default();

    if contains(&["node_modules", "bower_components"]) {
        "node_modules"
    } else if contains(&["overlay2", "buildkit", "docker-desktop-data", "containers", "containerd"])
        || file_name == "docker.raw"
        || (["docker_data.vhdx", "ext4.vhdx"].contains(&file_name.as_str())
            && contains(&["docker", "wsl"]))
    {
        "docker"
    } else if contains(&["shadercache", "dxcache", "glcache", "d3dscache", "metal shader cache"])
    {
        "shader_cache"
    } else if contains(&["nv_cache", "pipelinecache"])
    {
        "shader_cache"
    } else if contains(&[".m2"]) {
        "maven_cache"
    } else if contains(&[".gradle"]) {
        "gradle_cache"
    } else if contains(&[".cargo"]) {
        "cargo_cache"
    } else if contains(&[".npm", ".pnpm-store", ".yarn", "npm-cache", "yarn-cache"]) {
        "package_cache"
    } else if contains(&["target", "cmake-build-debug", "cmake-build-release", "build", ".next"]) {
        "build_cache"
    } else {
        "other"
    }
}

fn top_directory(root: &Path, file: &Path) -> String {
    match file.strip_prefix(root) {
        Ok(relative) => {
            let mut components = relative.components();
            match (components.next(), components.next()) {
                (Some(Component::Normal(name)), Some(_)) => name.to_string_lossy().to_string(),
                _ => "[Root files]".to_string(),
            }
        },
        Err(_) => "[Outside root]".to_string(),
    }
}

fn insert_file(heap: &mut LargeHeap, item: (u64, String, String, String), limit: usize) {
    if heap.len() < limit {
        heap.push(Reverse(item));
    } else if heap.peek().map(|entry| item.0 > (entry.0).0).unwrap_or(false) {
        heap.pop();
        heap.push(Reverse(item));
    }
}

fn insert_example(heap: &mut FileHeap, item: (u64, String, String), limit: usize) {
    if heap.len() < limit {
        heap.push(Reverse(item));
    } else if heap.peek().map(|entry| item.0 > (entry.0).0).unwrap_or(false) {
        heap.pop();
        heap.push(Reverse(item));
    }
}

fn hash_file(path: &str) -> Option<String> {
    let file = File::open(path).ok()?;
    let mut reader = BufReader::with_capacity(1024 * 1024, file);
    let mut hasher = blake3::Hasher::new();
    let mut buffer = vec![0u8; 1024 * 1024];
    loop {
        let read = reader.read(&mut buffer).ok()?;
        if read == 0 {
            break;
        }
        hasher.update(&buffer[..read]);
    }
    Some(hasher.finalize().to_hex().to_string())
}

fn find_duplicates(candidates: Vec<(u64, Vec<String>)>, started: Instant) -> Vec<DuplicateGroup> {
    let total: u64 = candidates.iter().map(|(_, paths)| paths.len() as u64).sum();
    let progress = Arc::new(Mutex::new(0u64));
    emit(json!({"type": "progress", "phase": "hash", "files": 0, "total": total}));

    candidates
        .par_iter()
        .flat_map_iter(|(size, paths)| {
            let mut groups: HashMap<String, Vec<String>> = HashMap::new();
            for path in paths {
                if let Some(hash) = hash_file(path) {
                    groups.entry(hash).or_default().push(path.clone());
                }
                if let Ok(mut completed) = progress.lock() {
                    *completed += 1;
                    if *completed % 20 == 0 || *completed == total {
                        emit(json!({
                            "type": "progress",
                            "phase": "hash",
                            "files": *completed,
                            "total": total,
                            "elapsed_ms": started.elapsed().as_millis()
                        }));
                    }
                }
            }
            groups
                .into_iter()
                .filter(|(_, files)| files.len() > 1)
                .map(|(hash, files)| DuplicateGroup {
                    size: *size,
                    hash,
                    files,
                })
                .collect::<Vec<_>>()
        })
        .collect()
}

fn parse_args() -> Result<(PathBuf, bool), String> {
    let mut args = env::args_os().skip(1);
    let mut root = None;
    let mut duplicates = false;
    while let Some(arg) = args.next() {
        if arg == "--path" {
            root = args.next().map(PathBuf::from);
        } else if arg == "--duplicates" {
            duplicates = true;
        } else if arg == "--help" || arg == "-h" {
            return Err("usage: space-engine --path <directory> [--duplicates]".to_string());
        }
    }
    root.map(|path| (path, duplicates)).ok_or_else(|| "missing --path".to_string())
}

fn run() -> Result<(), String> {
    let (root, duplicates_enabled) = parse_args()?;
    let metadata = std::fs::metadata(&root)
        .map_err(|error| format!("Cannot access {}: {}", root.display(), error))?;
    if !metadata.is_dir() {
        return Err(format!("{} is not a directory", root.display()));
    }

    let started = Instant::now();
    emit(json!({"type": "progress", "phase": "scan", "files": 0, "elapsed_ms": 0}));
    let state = Arc::new(Mutex::new(ScanState::default()));
    let processed = Arc::new(AtomicU64::new(0));
    let worker_count = std::thread::available_parallelism()
        .map(|value| value.get())
        .unwrap_or(4)
        .clamp(2, 32);

    let mut builder = WalkBuilder::new(&root);
    builder
        .standard_filters(false)
        .hidden(false)
        .git_ignore(false)
        .git_exclude(false)
        .parents(false)
        .ignore(false)
        .follow_links(false)
        .threads(worker_count);

    builder.build_parallel().run(|| {
        let shared = Arc::clone(&state);
        let processed = Arc::clone(&processed);
        let root = root.clone();
        let mut worker = WorkerAccumulator {
            shared,
            local: ScanState::default(),
        };
        Box::new(move |result| {
            match result {
                Ok(entry) => {
                    let path = entry.path();
                    let file_type = match entry.file_type() {
                        Some(value) => value,
                        None => return WalkState::Continue,
                    };
                    if file_type.is_dir() {
                        worker.local.dirs += 1;
                    } else if file_type.is_file() {
                        let size = match entry.metadata() {
                            Ok(value) => value.len(),
                            Err(_) => {
                                worker.local.skipped += 1;
                                return WalkState::Continue;
                            }
                        };
                        let path_string = path.to_string_lossy().to_string();
                        let name = path
                            .file_name()
                            .map(|value| value.to_string_lossy().to_string())
                            .unwrap_or_else(|| path_string.clone());
                        let category = classify(path).to_string();
                        let directory = top_directory(&root, path);
                        worker.local.files += 1;
                        worker.local.bytes = worker.local.bytes.saturating_add(size);
                        let folder_size = worker.local.top_directories.entry(directory).or_default();
                        *folder_size = folder_size.saturating_add(size);
                        let category_stat = worker.local.categories.entry(category.clone()).or_default();
                        category_stat.bytes = category_stat.bytes.saturating_add(size);
                        category_stat.files += 1;
                        insert_example(
                            &mut category_stat.examples,
                            (size, path_string.clone(), name.clone()),
                            120,
                        );
                        insert_file(
                            &mut worker.local.top_files,
                            (size, path_string.clone(), category, name),
                            1200,
                        );
                        if duplicates_enabled && size >= 4 * 1024 * 1024 {
                            worker.local.duplicate_candidates.entry(size).or_default().push(path_string);
                        }
                        let count = processed.fetch_add(1, Ordering::Relaxed) + 1;
                        if count % 5000 == 0 {
                            emit(json!({
                                "type": "progress",
                                "files": count,
                                "elapsed_ms": started.elapsed().as_millis()
                            }));
                        }
                    }
                }
                Err(_) => {
                    worker.local.skipped += 1;
                }
            }
            WalkState::Continue
        })
    });

    let mut state = Arc::try_unwrap(state)
        .map_err(|_| "scan state is still in use".to_string())?
        .into_inner()
        .map_err(|_| "scan state is unavailable".to_string())?;

    let duplicate_candidates: Vec<(u64, Vec<String>)> = if duplicates_enabled {
        state
            .duplicate_candidates
            .drain()
            .filter(|(_, files)| files.len() > 1)
            .collect()
    } else {
        Vec::new()
    };

    let duplicate_groups = if duplicates_enabled {
        find_duplicates(duplicate_candidates, started)
    } else {
        Vec::new()
    };

    let mut top_directories: Vec<(String, u64)> = state.top_directories.drain().collect();
    top_directories.sort_by(|a, b| b.1.cmp(&a.1));
    top_directories.truncate(80);
    let top_directories_json: Vec<Value> = top_directories
        .into_iter()
        .map(|(name, size)| {
            let path = if name == "[Root files]" {
                root.to_string_lossy().to_string()
            } else {
                root.join(&name).to_string_lossy().to_string()
            };
            json!({"name": name, "path": path, "size": size})
        })
        .collect();

    let mut categories: Vec<Value> = state
        .categories
        .drain()
        .map(|(id, stat)| {
            let examples: Vec<Value> = stat
                .examples
                .into_sorted_vec()
                .into_iter()
                .map(|Reverse((size, path, name))| json!({"size": size, "path": path, "name": name}))
                .collect();
            json!({"id": id, "bytes": stat.bytes, "files": stat.files, "examples": examples})
        })
        .collect();
    categories.sort_by(|a, b| {
        b.get("bytes")
            .and_then(Value::as_u64)
            .cmp(&a.get("bytes").and_then(Value::as_u64))
    });

    let top_files: Vec<Value> = state
        .top_files
        .into_sorted_vec()
        .into_iter()
        .map(|Reverse((size, path, category, name))| {
            json!({"size": size, "path": path, "category": category, "name": name})
        })
        .collect();

    let elapsed_ms = started.elapsed().as_millis();
    emit(json!({
        "type": "result",
        "root": root.to_string_lossy(),
        "bytes": state.bytes,
        "files": state.files,
        "directories": state.dirs,
        "skipped": state.skipped,
        "elapsed_ms": elapsed_ms,
        "top_directories": top_directories_json,
        "categories": categories,
        "top_files": top_files,
        "duplicate_groups": duplicate_groups
    }));
    Ok(())
}

fn main() {
    if let Err(error) = run() {
        emit(json!({"type": "error", "message": error}));
        std::process::exit(1);
    }
}

#[cfg(test)]
mod tests {
    use super::{classify, top_directory};
    use std::path::{Path, PathBuf};

    #[test]
    fn recognizes_node_dependencies() {
        let path = PathBuf::from("workspace").join("project").join("node_modules").join("react").join("index.js");
        assert_eq!(classify(&path), "node_modules");
    }

    #[test]
    fn recognizes_build_caches() {
        let path = PathBuf::from("workspace").join("project").join("target").join("release").join("app");
        assert_eq!(classify(&path), "build_cache");
    }

    #[test]
    fn keeps_root_files_in_root_bucket() {
        let root = Path::new("workspace/project");
        let file = root.join("archive.zip");
        assert_eq!(top_directory(root, &file), "[Root files]");
    }

    #[test]
    fn groups_nested_files_by_first_directory() {
        let root = Path::new("workspace/project");
        let file = root.join("assets/models/model.bin");
        assert_eq!(top_directory(root, &file), "assets");
    }
}

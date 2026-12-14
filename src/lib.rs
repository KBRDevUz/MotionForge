//! MotionForge format-preservation foundation. This is not a full animator yet.
pub mod msgpack;

use serde::Serialize;
use sha2::{Digest, Sha256};
use std::{
    collections::HashSet,
    fs::{File, OpenOptions},
    io::{self, BufReader, Read, Seek, SeekFrom, Write},
    path::Path,
};

const DOCUMENT_LIMIT: u64 = 64 * 1024 * 1024;
const ENTRY_LIMIT: u64 = 2 * 1024 * 1024 * 1024;
const ARCHIVE_LIMIT: u64 = 4 * 1024 * 1024 * 1024;
const ENTRY_COUNT_LIMIT: usize = 20_000;
const ZIP_HEADER: [u8; 4] = *b"PK\x03\x04";
const PRISMA_HEADER: [u8; 4] = *b"`K\x03\x04";

fn invalid(s: impl Into<String>) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, s.into())
}
fn zip_error(e: zip::result::ZipError) -> io::Error {
    invalid(e.to_string())
}
fn extension(name: &str) -> String {
    Path::new(name).extension().and_then(|x| x.to_str()).unwrap_or("").to_ascii_lowercase()
}
fn kind(name: &str) -> &'static str {
    if name.rsplit('/').next() == Some(".meta") { return "metadata"; }
    match extension(name).as_str() {
        "proj" => "prisma-project",
        "pobject" => "prisma-object",
        "pclip" => "prisma-clip",
        "mp4" | "mov" | "m4v" | "webm" | "mkv" | "avi" | "3gp" | "mpeg" | "mpg" | "ogv" | "ts" => "video",
        "mp3" | "wav" | "ogg" | "m4a" | "aac" | "flac" | "opus" => "audio",
        "png" | "jpg" | "jpeg" | "webp" | "bmp" | "tga" | "gif" => "image",
        "ttf" | "otf" => "font",
        "miproject" | "miobject" | "mimodel" | "miframes" | "miparticles" | "milanguage" | "midata" => "mine-imator-json",
        "mproj" | "mi" => "mine-imator-unverified",
        _ => "opaque",
    }
}

#[derive(Debug, Serialize)]
pub struct EntryReport {
    pub name: String,
    pub kind: &'static str,
    pub bytes: u64,
    pub sha256: String,
    pub binary: Option<msgpack::BinaryLayout>,
    pub json_root_keys: Option<Vec<String>>,
    pub warning: Option<String>,
}
#[derive(Debug, Serialize)]
pub struct Report {
    pub family: &'static str,
    pub source_bytes: u64,
    pub source_sha256: String,
    pub normalized_header_for_read: bool,
    pub entries: Vec<EntryReport>,
    pub warnings: Vec<String>,
}

fn hash_stream(r: &mut impl Read, max: u64, mut buffer: Option<&mut Vec<u8>>) -> io::Result<(u64, String)> {
    let mut hash = Sha256::new();
    let mut total = 0u64;
    let mut buf = [0u8; 64 * 1024];
    loop {
        let n = r.read(&mut buf)?;
        if n == 0 { break; }
        total = total.checked_add(n as u64).ok_or_else(|| invalid("size overflow"))?;
        if total > max { return Err(invalid("read size budget exceeded")); }
        hash.update(&buf[..n]);
        if let Some(bytes) = buffer.as_deref_mut() { bytes.extend_from_slice(&buf[..n]); }
    }
    Ok((total, format!("{:x}", hash.finalize())))
}

fn inspect_entry(name: String, r: &mut impl Read, size: u64) -> io::Result<EntryReport> {
    let k = kind(&name);
    let is_doc = matches!(k, "prisma-project" | "prisma-object" | "prisma-clip" | "metadata" | "mine-imator-json");
    let mut data = Vec::new();
    let mut binary = None;
    let mut json_root_keys = None;
    let mut warning = None;
    let parse_doc = is_doc && size <= DOCUMENT_LIMIT;
    let (bytes, sha256) = hash_stream(r, size.min(ENTRY_LIMIT), if parse_doc { Some(&mut data) } else { None })?;
    if bytes != size { return Err(invalid("entry size mismatch")); }
    if is_doc && !parse_doc {
        warning = Some("Document exceeds parse budget; retained as opaque bytes".into());
    } else if matches!(k, "prisma-project" | "prisma-object" | "prisma-clip") {
        match msgpack::inspect(&data) {
            Ok(layout) => binary = Some(layout),
            Err(e) => warning = Some(e.to_string()),
        }
    } else if matches!(k, "metadata" | "mine-imator-json") {
        let content = data.strip_prefix(&[0xef, 0xbb, 0xbf]).unwrap_or(&data);
        match serde_json::from_slice::<serde_json::Value>(content) {
            Ok(serde_json::Value::Object(fields)) => json_root_keys = Some(fields.keys().cloned().collect()),
            Ok(serde_json::Value::Array(_)) => json_root_keys = Some(Vec::new()),
            Ok(_) => warning = Some("Unexpected JSON root; retained without conversion".into()),
            Err(e) => warning = Some(format!("Unrecognized JSON document: {e}")),
        }
    } else if k == "mine-imator-unverified" {
        warning = Some("Legacy or unknown MI extension; no schema assumed".into());
    }
    Ok(EntryReport { name, kind: k, bytes, sha256, binary, json_root_keys, warning })
}

// A read-only view of the observed modified first local ZIP signature.
// Never rewrite the input or replace matching bytes elsewhere in the archive.
struct HeaderView<R> {
    inner: R,
    patch_first_byte: bool,
}
impl<R: Read + Seek> Read for HeaderView<R> {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        let start = self.inner.stream_position()?;
        let n = self.inner.read(out)?;
        if self.patch_first_byte && start == 0 && n > 0 { out[0] = b'P'; }
        Ok(n)
    }
}
impl<R: Seek> Seek for HeaderView<R> {
    fn seek(&mut self, position: SeekFrom) -> io::Result<u64> {
        self.inner.seek(position)
    }
}

fn safe_archive_name(name: &str) -> bool {
    !name.is_empty() && !name.starts_with('/') && !name.contains('\\') && !name.contains(':') && !name.contains('\0')
        && !name.split('/').any(|p| matches!(p, "." | ".."))
}

fn archive_report<R: Read + Seek>(reader: R, patch: bool) -> io::Result<Vec<EntryReport>> {
    let mut archive = zip::ZipArchive::new(HeaderView { inner: reader, patch_first_byte: patch }).map_err(zip_error)?;
    if archive.len() > ENTRY_COUNT_LIMIT { return Err(invalid("too many archive entries")); }
    let mut total = 0u64;
    let mut entries = Vec::new();
    let mut names = HashSet::new();
    for i in 0..archive.len() {
        let mut f = archive.by_index(i).map_err(zip_error)?;
        let name = f.name().to_owned();
        if !safe_archive_name(&name) || !names.insert(name.clone()) {
            return Err(invalid("unsafe or duplicate archive path"));
        }
        if f.is_dir() { continue; }
        let size = f.size();
        total = total.checked_add(size).ok_or_else(|| invalid("archive size overflow"))?;
        if size > ENTRY_LIMIT || total > ARCHIVE_LIMIT { return Err(invalid("archive expansion budget exceeded")); }
        entries.push(inspect_entry(name, &mut f, size)?);
    }
    if !entries.iter().any(|e| e.kind == "prisma-project") {
        return Err(invalid("ZIP has no Prisma .proj entry; arbitrary ZIP is not a supported project"));
    }
    Ok(entries)
}

pub fn inspect(path: &Path) -> io::Result<Report> {
    let file = File::open(path)?;
    if !file.metadata()?.is_file() { return Err(invalid("expected a regular file")); }
    let name = path.file_name().and_then(|n| n.to_str()).ok_or_else(|| invalid("invalid file name"))?;
    let ext = extension(name);
    let mut reader = BufReader::new(file);
    let mut header = [0u8; 4];
    reader.read_exact(&mut header)?;
    reader.seek(SeekFrom::Start(0))?;
    let (source_bytes, source_sha256) = hash_stream(&mut reader, ARCHIVE_LIMIT, None)?;
    reader.seek(SeekFrom::Start(0))?;
    let patch = header == PRISMA_HEADER;
    let (family, entries) = if matches!(ext.as_str(), "prisma" | "zip") {
        if header != ZIP_HEADER && !patch { return Err(invalid("unsupported archive signature")); }
        ("prisma-archive", archive_report(reader, patch)?)
    } else if matches!(kind(name), "prisma-project" | "prisma-object" | "prisma-clip") {
        ("prisma-binary", vec![inspect_entry(name.into(), &mut reader, source_bytes)?])
    } else if matches!(kind(name), "mine-imator-json" | "mine-imator-unverified") {
        ("mine-imator-native", vec![inspect_entry(name.into(), &mut reader, source_bytes)?])
    } else {
        return Err(invalid("unsupported file extension"));
    };
    let warnings = entries.iter().filter_map(|e| e.warning.as_ref().map(|w| format!("{}: {}", e.name, w))).collect();
    Ok(Report { family, source_bytes, source_sha256, normalized_header_for_read: patch, entries, warnings })
}

// Byte-for-byte backup, not a native exporter. Never overwrites an existing file.
pub fn copy_original(source: &Path, destination: &Path) -> io::Result<String> {
    let mut input = BufReader::new(File::open(source)?);
    if !input.get_ref().metadata()?.is_file() { return Err(invalid("expected a regular file")); }
    let mut output = OpenOptions::new().write(true).create_new(true).open(destination)?;
    let result = (|| {
        let mut buf = [0u8; 64 * 1024];
        let mut hash = Sha256::new();
        loop {
            let n = input.read(&mut buf)?;
            if n == 0 { break; }
            output.write_all(&buf[..n])?;
            hash.update(&buf[..n]);
        }
        output.sync_all()?;
        Ok::<_, io::Error>(format!("{:x}", hash.finalize()))
    })();
    drop(output);
    if result.is_err() { let _ = std::fs::remove_file(destination); }
    result
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::Cursor;
    use zip::{write::SimpleFileOptions, ZipWriter};

    fn archive(modified: bool, project_name: &str) -> Vec<u8> {
        let mut zip = ZipWriter::new(Cursor::new(Vec::new()));
        zip.start_file(project_name, SimpleFileOptions::default()).unwrap();
        zip.write_all(&[0x14, 0xd3, 0x82, 0x18, 0x91, 0xc0]).unwrap();
        zip.start_file("res/video.mp4", SimpleFileOptions::default()).unwrap();
        zip.write_all(b"synthetic video bytes; not a real video").unwrap();
        zip.start_file("res/unknown.bin", SimpleFileOptions::default()).unwrap();
        zip.write_all(b"opaque").unwrap();
        let mut bytes = zip.finish().unwrap().into_inner();
        if modified { bytes[0] = b'`'; }
        bytes
    }

    #[test]
    fn reads_prisma_signature_and_keeps_media_and_unknowns() {
        for patch in [false, true] {
            let bytes = archive(patch, "project.proj");
            let original = bytes.clone();
            let entries = archive_report(Cursor::new(&bytes), patch).unwrap();
            assert_eq!(entries.len(), 3);
            assert_eq!(entries[0].binary.as_ref().unwrap().top_level_values, 1);
            assert_eq!(entries[1].kind, "video");
            assert_eq!(entries[1].bytes, b"synthetic video bytes; not a real video".len() as u64);
            assert_eq!(entries[2].kind, "opaque");
            assert_eq!(bytes, original);
        }
    }

    #[test]
    fn rejects_traversal_and_non_prisma_archive() {
        assert!(archive_report(Cursor::new(archive(false, "../evil.proj")), false).is_err());
        assert!(archive_report(Cursor::new(archive(false, "fake.txt")), false).is_err());
    }

    #[test]
    fn mine_imator_unknown_json_fields_are_not_dropped_from_source() {
        let input = br#"{"format": 12, "su_custom": {"shader": 7}, "timelines": []}"#;
        let report = inspect_entry("x.miproject".into(), &mut &input[..], input.len() as u64).unwrap();
        assert!(report.json_root_keys.unwrap().contains(&"su_custom".to_string()));
        assert!(report.warning.is_none());
    }
}

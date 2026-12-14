use std::{env, io, path::Path, process::ExitCode};

fn run() -> Result<(), Box<dyn std::error::Error>> {
    let args: Vec<_> = env::args_os().skip(1).collect();
    match args.as_slice() {
        [cmd, source] if cmd == "inspect" => {
            let report = motionforge::inspect(Path::new(source))?;
            println!("{}", serde_json::to_string_pretty(&report)?);
        }
        [cmd, source, destination] if cmd == "copy-original" => {
            let digest = motionforge::copy_original(Path::new(source), Path::new(destination))?;
            println!("SHA-256: {digest}");
        }
        _ => return Err(io::Error::new(io::ErrorKind::InvalidInput,
            "Usage: motionforge inspect <native-file> | motionforge copy-original <source> <new-destination>").into()),
    }
    Ok(())
}

fn main() -> ExitCode {
    match run() {
        Ok(()) => ExitCode::SUCCESS,
        Err(e) => { eprintln!("motionforge: {e}"); ExitCode::FAILURE }
    }
}

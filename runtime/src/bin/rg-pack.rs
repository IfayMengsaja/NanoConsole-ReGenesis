use regenesis_runtime::{asset_pack::{pack, AssetPack}, vfs};
use std::{env, fs::{self, File, OpenOptions}, io, path::Path};

fn new_output(path:&Path, work:impl FnOnce(&mut File)->io::Result<()>) -> io::Result<()> {
    let mut f=OpenOptions::new().write(true).read(true).create_new(true).open(path)?;
    let result=work(&mut f).and_then(|_|f.sync_all());
    drop(f);
    if result.is_err() { let _=fs::remove_file(path); }
    result
}
fn run()->io::Result<()> {
    let args:Vec<_>=env::args_os().collect();
    if args.len()!=4 { return Err(io::Error::new(io::ErrorKind::InvalidInput,"Usage: rg-pack pack|verify|unpack INPUT OUTPUT (verify: PACK ORIGINAL) | pack-dir SRC_DIR DST_DIR | verify-dir PACKED_DIR SRC_DIR")); }
    let input=Path::new(&args[2]); let output=Path::new(&args[3]);
    match args[1].to_str() {
        Some("pack-dir")=>return vfs::pack_dir(input,output).map(|n|println!("packed {n} files")),
        Some("verify-dir")=>return vfs::verify_dir(input,output).map(|n|println!("verified {n} files")),
        _=>{}
    }
    let mut source=File::open(input)?;
    let meta=source.metadata()?;
    if !meta.is_file() { return Err(io::Error::new(io::ErrorKind::InvalidInput,"Input must be a regular file")); }
    match args[1].to_str() {
        Some("pack")=>new_output(output,|dst|{
            pack(&mut source,dst,meta.len())?;
            let mut reader=AssetPack::open(&mut *dst)?;
            reader.verify(&mut File::open(input)?)?;
            Ok(())
        }),
        Some("verify")=>AssetPack::open(source)?.verify(&mut File::open(output)?),
        Some("unpack")=>{ let mut reader=AssetPack::open(source)?; new_output(output,|dst|reader.extract(dst)) },
        _=>Err(io::Error::new(io::ErrorKind::InvalidInput,"Unknown operation")),
    }
}
fn main() {
    if let Err(e)=run() { eprintln!("rg-pack: {e}"); std::process::exit(1); }
    println!("rg-pack: OK");
}

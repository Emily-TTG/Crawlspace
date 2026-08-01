use std::env;
use std::fs;
use std::io::Write;
use std::process;

use anyhow::Context;

#[derive(Debug, serde::Deserialize)]
#[allow(dead_code)]
struct Record {
	#[serde(rename = "Address Block")]
	address_block: String,
	#[serde(rename = "Name")]
	name: String,
	#[serde(rename = "RFC")]
	rfc: String,
	#[serde(rename = "Allocation Date")]
	allocation_date: String,
	#[serde(rename = "Termination Date")]
	termination_date: String,
	#[serde(rename = "Source")]
	source: String,
	#[serde(rename = "Destination")]
	destination: String,
	#[serde(rename = "Forwardable")]
	forwardable: String,
	#[serde(rename = "Globally Reachable")]
	globally_reachable: String,
	#[serde(rename = "Reserved-by-Protocol")]
	reserved_by_protocol: String
}

fn fatal_read(
		path: &str,
		context: &'static str) -> Result<String, anyhow::Error> {

	fs::read_to_string(path).with_context(|| format!("{} '{}'", context, path))
}

fn make_block(
		version: &str,
		path: &str,
		generated: &mut String) -> Result<(), anyhow::Error> {

	let mut reader = csv::Reader::from_path(path)?;

	generated.push_str(format!(
			"\tstatic const boost::asio::ip::network_{version} ip{version}_blocks[] = {{\n").as_str());

	for entry in reader.deserialize() {
		let record: Record = entry?;
		if record.globally_reachable == "True" { continue; }

		generated.push_str(format!(
				"\t\t\t// {}; {}\n",
				record.rfc.replace("\n        ", ""),
				record.name).as_str());

		for block in record.address_block.split(", ") {
			// Need to trim the tail off blocks with citations.
			let space = block.find(' ');
			let end = space.unwrap_or(block.len());
			let slice = &block[0..end];

			generated.push_str(format!(
					"\t\t\tboost::asio::ip::make_network_{version}(\"{slice}\"),\n").as_str());
		}
	}

	generated.push_str("\t};");

	Ok(())
}

fn run() -> Result<(), anyhow::Error> {
	let argv: Vec<String> = env::args().collect();

	if argv.len() != 5 {
		eprintln!("usage: ianagen ipv4.csv ipv6.csv template.inl.in generated.inl");
		process::exit(1);
	}

	let template: String = fatal_read(
			&argv[3],
			"unable to read template")?;

	let mut generated = String::new();

	make_block("v4", &argv[1], &mut generated)?;
	generated.push_str("\n\n");
	make_block("v6", &argv[2], &mut generated)?;

	let mut file = fs::File::create(&argv[4])?;

	file.write_all(
			template.replace("{{IANA}}", generated.as_str()).as_bytes())?;

	Ok(())
}

fn main() {
	if let Err(error) = run() {
		eprintln!("{}", error);
		process::exit(1);
	}
}

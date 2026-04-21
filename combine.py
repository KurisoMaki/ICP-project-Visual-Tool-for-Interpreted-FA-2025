import os

def collect_text_files(directory):
    all_text = ""
    for root, _, files in os.walk(directory):
        for file in files:
            file_path = os.path.join(root, file)
            # Only include text-based files
            if file.endswith(".cpp") or file.endswith(".h") or file.endswith(".qml") or file.endswith(".txt"):
                try:
                    with open(file_path, 'r', encoding='utf-8') as f:
                        content = f.read()
                        all_text += f"\n--- {file_path} ---\n"  # optional: mark source file
                        all_text += content + "\n"
                except Exception as e:
                    print(f"Failed to read {file_path}: {e}")
    return all_text

def write_to_output_file(output_path, text):
    with open(output_path, 'w', encoding='utf-8') as f:
        f.write(text)

if __name__ == "__main__":
    source_directory = "src"  # change this
    output_file = "combined_output.txt"

    combined_text = collect_text_files(source_directory)
    write_to_output_file(output_file, combined_text)
    print(f"Text from all files saved to: {output_file}")

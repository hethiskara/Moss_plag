import mosspy
import os
import zipfile
import shutil
from pathlib import Path
from collections import defaultdict

# Configuration
userid = 834299822  # Your MOSS user ID

# Language configurations - maps file extensions to MOSS language names
LANGUAGE_CONFIG = {
    'c': {
        'extensions': ['.c', '.h'],
        'moss_language': 'c'
    },
    'cpp': {
        'extensions': ['.cpp', '.cc', '.cxx', '.hpp', '.hxx', '.h++'],
        'moss_language': 'cc'
    },
    'java': {
        'extensions': ['.java'],
        'moss_language': 'java'
    },
    'python': {
        'extensions': ['.py'],
        'moss_language': 'python'
    },
    'javascript': {
        'extensions': ['.js', '.jsx'],
        'moss_language': 'javascript'
    }
}

base_directory = "CSEN 233 FALL 2025 PROJECTS"
output_directory = "extracted_submissions"
report_directory = "plagiarism_reports"

def extract_student_submissions(base_dir, output_dir):
    """
    Extract all zip files from student Programming Assignment folders OR copy already extracted files
    """
    # Clean up previous extraction if exists
    if os.path.exists(output_dir):
        shutil.rmtree(output_dir)
    os.makedirs(output_dir)
    
    student_folders = [f for f in os.listdir(base_dir) 
                      if os.path.isdir(os.path.join(base_dir, f)) and not f.startswith('.')]
    
    # Sort student folders alphabetically
    student_folders.sort()
    
    print(f"Found {len(student_folders)} student folders")
    print("-" * 60)
    
    extracted_count = 0
    copied_count = 0
    
    for student_name in student_folders:
        student_path = os.path.join(base_dir, student_name)
        programming_assignment_path = os.path.join(student_path, "Programming Assignment")
        
        if not os.path.exists(programming_assignment_path):
            print(f"⚠️  No 'Programming Assignment' folder for {student_name}")
            continue
        
        # Create a folder for this student's files
        student_output_path = os.path.join(output_dir, student_name.replace(" ", "_"))
        os.makedirs(student_output_path, exist_ok=True)
        
        # Find all zip files
        zip_files = [f for f in os.listdir(programming_assignment_path) if f.endswith('.zip')]
        
        # Check for already extracted folders (non-zip files/folders)
        other_items = [f for f in os.listdir(programming_assignment_path) 
                      if not f.endswith('.zip') and not f.startswith('.') and f != '__MACOSX']
        
        if zip_files:
            print(f"📦 Extracting {len(zip_files)} zip file(s) for {student_name}")
            for zip_file in zip_files:
                zip_path = os.path.join(programming_assignment_path, zip_file)
                try:
                    with zipfile.ZipFile(zip_path, 'r') as zip_ref:
                        zip_ref.extractall(student_output_path)
                    extracted_count += 1
                except Exception as e:
                    print(f"   ❌ Error extracting {zip_file}: {e}")
        
        if other_items:
            print(f"📁 Copying {len(other_items)} extracted folder(s)/file(s) for {student_name}")
            for item in other_items:
                src_path = os.path.join(programming_assignment_path, item)
                dst_path = os.path.join(student_output_path, item)
                try:
                    if os.path.isdir(src_path):
                        shutil.copytree(src_path, dst_path, ignore=shutil.ignore_patterns('.*', '__MACOSX'))
                    else:
                        shutil.copy2(src_path, dst_path)
                    copied_count += 1
                except Exception as e:
                    print(f"   ❌ Error copying {item}: {e}")
        
        if not zip_files and not other_items:
            print(f"⚠️  No files found for {student_name}")
    
    print("-" * 60)
    if extracted_count > 0:
        print(f"✅ Successfully extracted {extracted_count} zip files")
    if copied_count > 0:
        print(f"✅ Successfully copied {copied_count} extracted folders/files")
    print()
    return output_dir

def find_code_files_by_language(directory):
    """
    Recursively find all code files and group them by language
    Returns: dict with language as key and list of (file_path, display_name) tuples
    Files are sorted by student name then file path for consistent ordering
    """
    files_by_language = defaultdict(list)
    
    for root, dirs, files in os.walk(directory):
        # Skip __MACOSX and other hidden folders
        dirs[:] = [d for d in dirs if not d.startswith('.') and d != '__MACOSX']
        
        for file in files:
            file_lower = file.lower()
            file_path = os.path.join(root, file)
            
            # Create a clean display name with student name first
            relative_path = os.path.relpath(file_path, directory)
            # Replace spaces with underscores and backslashes with forward slashes
            display_name = relative_path.replace(" ", "_").replace("\\", "/")
            
            # Check which language this file belongs to
            for lang_name, lang_config in LANGUAGE_CONFIG.items():
                if any(file_lower.endswith(ext) for ext in lang_config['extensions']):
                    files_by_language[lang_name].append((file_path, display_name))
                    break
    
    # Sort files by display name (which starts with student name) for alphabetical ordering
    for lang_name in files_by_language:
        files_by_language[lang_name].sort(key=lambda x: x[1])
    
    return files_by_language

def run_moss_check_for_language(lang_name, code_files, report_dir):
    """
    Run MOSS plagiarism detection for a specific language
    code_files: list of (file_path, display_name) tuples
    """
    lang_config = LANGUAGE_CONFIG[lang_name]
    moss_language = lang_config['moss_language']
    
    print(f"   Language: {lang_name.upper()} (MOSS type: {moss_language})")
    print(f"   Files: {len(code_files)}")
    print()
    
    # Create MOSS instance for this language
    m = mosspy.Moss(userid, moss_language)
    
    # Configure MOSS settings
    m.setIgnoreLimit(10)  # Ignore matches that appear in 10+ files (common code)
    m.setNumberOfMatchingFiles(250)  # Show top 250 matches
    
    # Optional: Add base files (template/starter code) to exclude from plagiarism
    # Uncomment and modify if you have starter code:
    # base_file = f"starter_code.{lang_config['extensions'][0].strip('.')}"
    # if os.path.exists(base_file):
    #     m.addBaseFile(base_file)
    
    # Add all code files to MOSS (already sorted alphabetically)
    print(f"   Uploading {len(code_files)} files to MOSS (alphabetically by student)...")
    for file_path, display_name in code_files:
        try:
            m.addFile(file_path, display_name)
        except Exception as e:
            print(f"   ⚠️  Error adding {display_name}: {e}")
    
    # Send to MOSS
    print(f"   Sending to MOSS server...")
    url = m.send(lambda file_path, display_name: print('*', end='', flush=True))
    print()
    print()
    
    if url:
        print(f"   ✅ MOSS Analysis Complete for {lang_name.upper()}!")
        print(f"   📊 Report URL: {url}")
        print()
        
        # Create language-specific report directory
        lang_report_dir = os.path.join(report_dir, lang_name)
        os.makedirs(lang_report_dir, exist_ok=True)
        
        # Save the main report page
        report_html = os.path.join(lang_report_dir, f"moss_report_{lang_name}.html")
        print(f"   💾 Saving report to: {report_html}")
        m.saveWebPage(url, report_html)
        
        # Download full report with code comparisons
        detailed_report_dir = os.path.join(lang_report_dir, "detailed_report")
        print(f"   💾 Downloading detailed report...")
        mosspy.download_report(url, detailed_report_dir, connections=8, log_level=20,
                              on_read=lambda url: print('*', end='', flush=True))
        print()
        print()
        return {
            'language': lang_name,
            'url': url,
            'report_html': report_html,
            'detailed_dir': detailed_report_dir,
            'file_count': len(code_files)
        }
    else:
        print(f"   ❌ Failed to get report URL from MOSS for {lang_name}")
        return None

def run_moss_check(output_dir, report_dir):
    """
    Run MOSS plagiarism detection on extracted files for all detected languages
    """
    print("🔍 Running MOSS plagiarism detection...")
    print("-" * 60)
    
    # Find all code files grouped by language
    files_by_language = find_code_files_by_language(output_dir)
    
    if not files_by_language:
        print("❌ No code files found!")
        print(f"   Searched in: {os.path.abspath(output_dir)}")
        print(f"   Looking for extensions: {[ext for config in LANGUAGE_CONFIG.values() for ext in config['extensions']]}")
        return
    
    # Sort languages alphabetically for consistent output
    sorted_languages = sorted(files_by_language.keys())
    
    print(f"✅ Detected code files in {len(files_by_language)} language(s):")
    for lang in sorted_languages:
        files = files_by_language[lang]
        print(f"   • {lang.upper()}: {len(files)} files")
    print()
    print("-" * 60)
    
    # Create main report directory
    os.makedirs(report_dir, exist_ok=True)
    
    # Run MOSS for each language separately (in alphabetical order)
    results = []
    for lang_name in sorted_languages:
        code_files = files_by_language[lang_name]
        print(f"\n{'='*60}")
        print(f"🔍 Analyzing {lang_name.upper()} files")
        print("=" * 60)
        result = run_moss_check_for_language(lang_name, code_files, report_dir)
        if result:
            results.append(result)
        print()
    
    # Print summary
    if results:
        print("=" * 60)
        print("✅ ALL MOSS ANALYSES COMPLETE!")
        print("=" * 60)
        print()
        print("📊 Summary of Reports:")
        print()
        for result in sorted(results, key=lambda x: x['language']):
            print(f"  {result['language'].upper()} ({result['file_count']} files)")
            print(f"    📁 Report: {os.path.abspath(result['report_html'])}")
            print(f"    🔗 Online: {result['url']}")
            print()
    else:
        print("❌ No reports were generated")

def main():
    print("=" * 60)
    print("🎓 MOSS Plagiarism Detection for CSEN 233")
    print("   Multi-Language Support (C, C++, Java, Python, JavaScript)")
    print("=" * 60)
    print()
    
    # Check if base directory exists
    if not os.path.exists(base_directory):
        print(f"❌ Error: Directory '{base_directory}' not found!")
        print(f"   Current working directory: {os.getcwd()}")
        return
    
    # Step 1: Extract all submissions
    print("STEP 1: Extracting student submissions")
    print("=" * 60)
    extract_student_submissions(base_directory, output_directory)
    
    # Step 2: Run MOSS for each detected language
    print("STEP 2: Running MOSS plagiarism detection")
    print("=" * 60)
    run_moss_check(output_directory, report_directory)
    
    print()
    print("🎉 Process complete!")
    print()
    print("📖 Next steps:")
    print("   1. Check the plagiarism_reports/ folder")
    print("   2. Each language has its own subfolder with reports")
    print("   3. Open moss_report_[language].html files in your browser")
    print("   4. Review similarity percentages between students")
    print("   5. High similarity (>70%) may indicate plagiarism")
    print()
    print(f"📁 Reports saved to: {os.path.abspath(report_directory)}")

if __name__ == "__main__":
    main()


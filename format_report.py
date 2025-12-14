#!/usr/bin/env python3
"""
Post-process MOSS HTML reports to sort them alphabetically and improve formatting
"""

import re
import os
from pathlib import Path

def extract_student_name(file_path):
    """Extract the first student name from a file path"""
    # Remove leading/trailing whitespace
    file_path = file_path.strip()
    # Get the first part before any path separator or special character
    parts = re.split(r'[/\\]', file_path)
    if parts:
        return parts[0].replace('_', ' ').strip()
    return file_path

def parse_moss_html(html_content):
    """Parse MOSS HTML and extract the comparison rows"""
    # Find all table rows with comparison data
    pattern = r'<TR><TD><A HREF="([^"]+)">([^<]+)</A>\s*<TD><A HREF="([^"]+)">([^<]+)</A>\s*<TD ALIGN=right>(\d+)'
    
    matches = re.findall(pattern, html_content)
    
    rows = []
    for match in matches:
        url1, file1, url2, file2, lines = match
        # Extract student names for sorting
        student1 = extract_student_name(file1)
        student2 = extract_student_name(file2)
        # Create a sort key (alphabetically by first student, then second)
        sort_key = (student1.lower(), student2.lower())
        
        rows.append({
            'url1': url1,
            'file1': file1,
            'url2': url2,
            'file2': file2,
            'lines': lines,
            'student1': student1,
            'student2': student2,
            'sort_key': sort_key
        })
    
    return rows

def create_formatted_html(rows, original_html):
    """Create a beautifully formatted HTML report"""
    
    # Sort rows alphabetically
    rows.sort(key=lambda x: x['sort_key'])
    
    # Create the table rows
    table_rows = []
    for i, row in enumerate(rows, 1):
        # Add alternating row colors for better readability
        row_class = 'even' if i % 2 == 0 else 'odd'
        table_row = f'''<TR class="{row_class}">
<TD>{i}</TD>
<TD><A HREF="{row['url1']}">{row['file1']}</A></TD>
<TD><A HREF="{row['url2']}">{row['file2']}</A></TD>
<TD ALIGN=right>{row['lines']}</TD>
</TR>'''
        table_rows.append(table_row)
    
    table_html = '\n'.join(table_rows)
    
    # Extract header information from original HTML
    header_match = re.search(r'<H1>.*?</H1>.*?<PRE>.*?</PRE>', original_html, re.DOTALL)
    header = header_match.group(0) if header_match else '<H1>Moss Results</H1>'
    
    # Extract footer links from original HTML
    footer_match = re.search(r'\[ <A HREF.*?Submission Scripts.*?\]', original_html, re.DOTALL)
    footer_links = footer_match.group(0) if footer_match else ''
    
    # Create beautiful HTML with improved styling
    html = f'''<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<title>MOSS Plagiarism Report - Alphabetically Sorted</title>
<style>
body {{
    font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Oxygen, Ubuntu, Cantarell, sans-serif;
    margin: 40px;
    background-color: #f5f5f5;
    line-height: 1.6;
}}
.container {{
    max-width: 1400px;
    margin: 0 auto;
    background: white;
    padding: 30px;
    border-radius: 8px;
    box-shadow: 0 2px 4px rgba(0,0,0,0.1);
}}
h1 {{
    color: #2c3e50;
    border-bottom: 3px solid #3498db;
    padding-bottom: 10px;
}}
pre {{
    background: #ecf0f1;
    padding: 15px;
    border-radius: 4px;
    border-left: 4px solid #3498db;
}}
.info {{
    background: #e8f4f8;
    padding: 15px;
    border-radius: 4px;
    margin: 20px 0;
    border-left: 4px solid #3498db;
}}
table {{
    width: 100%;
    border-collapse: collapse;
    margin-top: 20px;
    box-shadow: 0 1px 3px rgba(0,0,0,0.1);
}}
th {{
    background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
    color: white;
    padding: 15px;
    text-align: left;
    font-weight: 600;
    text-transform: uppercase;
    font-size: 12px;
    letter-spacing: 0.5px;
}}
td {{
    padding: 12px 15px;
    border-bottom: 1px solid #e0e0e0;
}}
tr.odd {{
    background-color: #ffffff;
}}
tr.even {{
    background-color: #f8f9fa;
}}
tr:hover {{
    background-color: #e3f2fd !important;
    cursor: pointer;
}}
a {{
    color: #3498db;
    text-decoration: none;
    font-weight: 500;
}}
a:hover {{
    color: #2980b9;
    text-decoration: underline;
}}
.footer {{
    margin-top: 30px;
    padding-top: 20px;
    border-top: 1px solid #e0e0e0;
    color: #7f8c8d;
    font-size: 14px;
}}
.stats {{
    display: flex;
    gap: 20px;
    margin: 20px 0;
}}
.stat-box {{
    flex: 1;
    background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
    color: white;
    padding: 20px;
    border-radius: 6px;
    text-align: center;
}}
.stat-number {{
    font-size: 32px;
    font-weight: bold;
    margin-bottom: 5px;
}}
.stat-label {{
    font-size: 14px;
    opacity: 0.9;
}}
</style>
</head>
<body>
<div class="container">
{header}

<div class="info">
<strong>📊 Report sorted alphabetically by student name</strong><br>
Click any comparison to see detailed side-by-side code analysis.
</div>

<div class="stats">
<div class="stat-box">
<div class="stat-number">{len(rows)}</div>
<div class="stat-label">Total Comparisons</div>
</div>
<div class="stat-box">
<div class="stat-number">{len(set([r['student1'] for r in rows] + [r['student2'] for r in rows]))}</div>
<div class="stat-label">Students Analyzed</div>
</div>
</div>

<table>
<thead>
<tr>
<th style="width: 50px;">#</th>
<th style="width: 40%;">File 1</th>
<th style="width: 40%;">File 2</th>
<th style="width: 100px; text-align: right;">Lines Matched</th>
</tr>
</thead>
<tbody>
{table_html}
</tbody>
</table>

<div class="footer">
{footer_links}
<p>Generated by MOSS (Measure of Software Similarity) - Stanford University</p>
<p>Report formatted and sorted alphabetically for easier review</p>
</div>
</div>
</body>
</html>'''
    
    return html

def process_moss_report(input_file, output_file=None):
    """Process a MOSS HTML report and create a formatted version"""
    if not os.path.exists(input_file):
        print(f"❌ Error: File not found: {input_file}")
        return False
    
    # Read original HTML
    with open(input_file, 'r', encoding='utf-8', errors='ignore') as f:
        html_content = f.read()
    
    # Parse the report
    print(f"📖 Parsing {input_file}...")
    rows = parse_moss_html(html_content)
    
    if not rows:
        print("⚠️  No comparison data found in HTML file")
        return False
    
    print(f"   Found {len(rows)} comparisons")
    
    # Create formatted HTML
    print("✨ Creating formatted report...")
    formatted_html = create_formatted_html(rows, html_content)
    
    # Determine output file name
    if output_file is None:
        base_name = os.path.splitext(input_file)[0]
        output_file = f"{base_name}_formatted.html"
    
    # Save formatted HTML
    with open(output_file, 'w', encoding='utf-8') as f:
        f.write(formatted_html)
    
    print(f"✅ Formatted report saved to: {output_file}")
    print(f"📁 Full path: {os.path.abspath(output_file)}")
    return True

def main():
    """Process all MOSS reports in the plagiarism_reports directory"""
    print("=" * 60)
    print("🎨 MOSS Report Formatter")
    print("   Sorts reports alphabetically & improves styling")
    print("=" * 60)
    print()
    
    report_dir = "plagiarism_reports"
    
    if not os.path.exists(report_dir):
        print(f"❌ Error: {report_dir} directory not found!")
        return
    
    # Find all MOSS report HTML files
    html_files = []
    for root, dirs, files in os.walk(report_dir):
        for file in files:
            if file.startswith('moss_report_') and file.endswith('.html') and 'formatted' not in file:
                html_files.append(os.path.join(root, file))
    
    if not html_files:
        print(f"⚠️  No MOSS report files found in {report_dir}")
        return
    
    print(f"Found {len(html_files)} report(s) to format:\n")
    
    for html_file in html_files:
        process_moss_report(html_file)
        print()
    
    print("=" * 60)
    print("✅ All reports formatted successfully!")
    print("=" * 60)
    print()
    print("📖 Next steps:")
    print("   1. Open the *_formatted.html files in your browser")
    print("   2. Reports are now sorted alphabetically by student name")
    print("   3. Enjoy the improved styling and readability!")

if __name__ == "__main__":
    main()




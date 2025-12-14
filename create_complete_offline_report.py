#!/usr/bin/env python3
"""
Create a complete offline MOSS report with all frame files downloaded
"""

import re
import os
import time
from pathlib import Path
from collections import defaultdict

try:
    from urllib.request import urlopen
    from urllib.parse import urljoin
except ImportError:
    from urllib2 import urlopen
    from urlparse import urljoin

def extract_student_name(file_path):
    """Extract the student name from a file path"""
    file_path = file_path.strip()
    parts = re.split(r'[/\\]', file_path)
    if parts:
        return parts[0].replace('_', ' ').strip()
    return file_path

def parse_moss_html(html_content):
    """Parse MOSS HTML and extract comparison rows with URLs"""
    pattern = r'<TR><TD><A HREF="([^"]+)">([^<]+)</A>\s*<TD><A HREF="([^"]+)">([^<]+)</A>\s*<TD ALIGN=right>(\d+)'
    matches = re.findall(pattern, html_content)
    
    rows = []
    for match in matches:
        url1, file1, url2, file2, lines = match
        student1 = extract_student_name(file1)
        student2 = extract_student_name(file2)
        
        # Skip same-student comparisons
        if student1.lower() == student2.lower():
            continue
        
        rows.append({
            'url1': url1,
            'file1': file1,
            'url2': url2,
            'file2': file2,
            'lines': int(lines),
            'student1': student1,
            'student2': student2,
        })
    
    return rows

def download_url(url, timeout=10):
    """Download content from URL"""
    try:
        response = urlopen(url, timeout=timeout)
        return response.read().decode('utf-8', errors='ignore')
    except Exception as e:
        print(f"      Failed: {e}")
        return None

def download_comparison_with_frames(url, output_dir, match_num):
    """Download comparison page and all its frame files"""
    try:
        # Download main page
        main_content = download_url(url)
        if not main_content:
            return False
        
        # Extract frame sources
        frame_pattern = r'SRC="([^"]+)"'
        frames = re.findall(frame_pattern, main_content)
        
        # Download each frame
        base_url = url.rsplit('/', 1)[0] + '/'
        frame_files = {}
        
        for frame_src in frames:
            frame_url = urljoin(base_url, frame_src)
            frame_content = download_url(frame_url)
            if frame_content:
                # Save frame with local filename
                local_frame = f"match{match_num:03d}_{frame_src}"
                frame_path = os.path.join(output_dir, local_frame)
                with open(frame_path, 'w', encoding='utf-8') as f:
                    f.write(frame_content)
                frame_files[frame_src] = local_frame
        
        # Update main content to use local frame files
        for original, local in frame_files.items():
            main_content = main_content.replace(f'SRC="{original}"', f'SRC="{local}"')
        
        # Save main file
        main_path = os.path.join(output_dir, f"match{match_num:03d}.html")
        with open(main_path, 'w', encoding='utf-8') as f:
            f.write(main_content)
        
        return True
    except Exception as e:
        print(f"      Error: {e}")
        return False

def calculate_similarity_percentage(file_path):
    """Extract similarity percentage from file path"""
    match = re.search(r'\((\d+)%\)', file_path)
    if match:
        return int(match.group(1))
    return 0

def create_student_summary(rows):
    """Create a summary for each student showing their plagiarism cases"""
    student_data = defaultdict(lambda: {
        'cases': [],
        'max_similarity': 0,
        'total_matches': 0,
        'students_matched': set()
    })
    
    for row in rows:
        student1 = row['student1']
        student2 = row['student2']
        
        sim1 = calculate_similarity_percentage(row['file1'])
        sim2 = calculate_similarity_percentage(row['file2'])
        
        # Add case for student1
        student_data[student1]['cases'].append({
            'other_student': student2,
            'file1': row['file1'],
            'file2': row['file2'],
            'url': row['url1'],
            'local_file': row.get('local_file1', ''),
            'similarity': sim1,
            'lines': row['lines']
        })
        student_data[student1]['max_similarity'] = max(student_data[student1]['max_similarity'], sim1)
        student_data[student1]['total_matches'] += 1
        student_data[student1]['students_matched'].add(student2)
        
        # Add case for student2
        student_data[student2]['cases'].append({
            'other_student': student1,
            'file1': row['file2'],
            'file2': row['file1'],
            'url': row['url2'],
            'local_file': row.get('local_file2', ''),
            'similarity': sim2,
            'lines': row['lines']
        })
        student_data[student2]['max_similarity'] = max(student_data[student2]['max_similarity'], sim2)
        student_data[student2]['total_matches'] += 1
        student_data[student2]['students_matched'].add(student1)
    
    # Sort cases by similarity (highest first) for each student
    for student in student_data:
        student_data[student]['cases'].sort(key=lambda x: x['similarity'], reverse=True)
    
    return student_data

def create_offline_html(student_data, original_html):
    """Create an offline HTML report with local file links"""
    
    sorted_students = sorted(student_data.keys())
    
    table_rows = []
    for i, student in enumerate(sorted_students, 1):
        data = student_data[student]
        max_sim = data['max_similarity']
        num_students = len(data['students_matched'])
        num_cases = data['total_matches']
        
        if max_sim >= 70:
            risk_level = "🔴 High Risk"
            risk_class = "high-risk"
        elif max_sim >= 40:
            risk_level = "🟡 Medium Risk"
            risk_class = "medium-risk"
        else:
            risk_level = "🟢 Low Risk"
            risk_class = "low-risk"
        
        detail_rows = []
        for j, case in enumerate(data['cases'], 1):
            # Use local file if available, otherwise online URL
            link_target = case['local_file'] if case['local_file'] else case['url']
            detail_rows.append(f'''
            <tr class="detail-row detail-{i}" style="display:none;">
                <td style="padding-left: 40px;">└─ {j}</td>
                <td><a href="{link_target}" target="_blank">{case['file1']}</a></td>
                <td>{case['other_student']}</td>
                <td style="text-align:center; font-weight:bold; color: {"#e74c3c" if case["similarity"] >= 70 else "#f39c12" if case["similarity"] >= 40 else "#27ae60"};">{case['similarity']}%</td>
                <td style="text-align:right;">{case['lines']}</td>
            </tr>''')
        
        row_class = 'even' if i % 2 == 0 else 'odd'
        table_rows.append(f'''
        <tr class="student-row {row_class} {risk_class}" onclick="toggleDetails({i})" style="cursor:pointer;">
            <td><span class="toggle-icon" id="icon-{i}">▶</span> {i}</td>
            <td><strong>{student}</strong></td>
            <td style="text-align:center;">{num_students}</td>
            <td style="text-align:center;">{num_cases}</td>
            <td style="text-align:center; font-weight:bold; font-size:18px;">{max_sim}%</td>
            <td style="text-align:center;">{risk_level}</td>
        </tr>
        {''.join(detail_rows)}''')
    
    table_html = '\n'.join(table_rows)
    
    header_match = re.search(r'<H1>.*?</H1>.*?<PRE>.*?</PRE>', original_html, re.DOTALL)
    header = header_match.group(0) if header_match else '<H1>Moss Results</H1>'
    
    html = f'''<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<title>MOSS Plagiarism Report - Complete Offline Version</title>
<style>
body {{
    font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Oxygen, Ubuntu, Cantarell, sans-serif;
    margin: 40px;
    background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
    line-height: 1.6;
    min-height: 100vh;
}}
.container {{
    max-width: 1600px;
    margin: 0 auto;
    background: white;
    padding: 40px;
    border-radius: 12px;
    box-shadow: 0 10px 40px rgba(0,0,0,0.3);
}}
h1 {{
    color: #2c3e50;
    border-bottom: 4px solid #667eea;
    padding-bottom: 15px;
    margin-bottom: 30px;
}}
pre {{
    background: #f8f9fa;
    padding: 15px;
    border-radius: 6px;
    border-left: 4px solid #667eea;
}}
.info {{
    background: linear-gradient(135deg, #d4edda 0%, #c3e6cb 100%);
    padding: 20px;
    border-radius: 8px;
    margin: 20px 0;
    border-left: 5px solid #28a745;
}}
.info strong {{
    color: #155724;
    font-size: 18px;
}}
.offline-badge {{
    display: inline-block;
    background: #28a745;
    color: white;
    padding: 5px 15px;
    border-radius: 20px;
    font-size: 14px;
    font-weight: bold;
    margin-left: 10px;
}}
.stats {{
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(200px, 1fr));
    gap: 20px;
    margin: 30px 0;
}}
.stat-box {{
    background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
    color: white;
    padding: 25px;
    border-radius: 10px;
    text-align: center;
    box-shadow: 0 4px 15px rgba(102,126,234,0.3);
    transition: transform 0.3s;
}}
.stat-box:hover {{
    transform: translateY(-5px);
}}
.stat-number {{
    font-size: 36px;
    font-weight: bold;
    margin-bottom: 8px;
}}
.stat-label {{
    font-size: 14px;
    opacity: 0.95;
    text-transform: uppercase;
    letter-spacing: 1px;
}}
table {{
    width: 100%;
    border-collapse: collapse;
    margin-top: 30px;
    box-shadow: 0 2px 8px rgba(0,0,0,0.1);
}}
th {{
    background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
    color: white;
    padding: 18px 15px;
    text-align: left;
    font-weight: 600;
    text-transform: uppercase;
    font-size: 13px;
    letter-spacing: 0.5px;
    position: sticky;
    top: 0;
    z-index: 10;
}}
td {{
    padding: 15px;
    border-bottom: 1px solid #e0e0e0;
}}
.student-row {{
    font-weight: 500;
    transition: all 0.2s;
}}
.student-row:hover {{
    background-color: #e8eaf6 !important;
    box-shadow: 0 2px 8px rgba(0,0,0,0.1);
}}
.student-row.odd {{
    background-color: #ffffff;
}}
.student-row.even {{
    background-color: #f8f9fa;
}}
.detail-row {{
    background-color: #f0f4f8 !important;
    font-size: 14px;
    border-left: 4px solid #667eea;
}}
.detail-row:hover {{
    background-color: #e3f2fd !important;
}}
.high-risk {{
    border-left: 5px solid #e74c3c;
}}
.medium-risk {{
    border-left: 5px solid #f39c12;
}}
.low-risk {{
    border-left: 5px solid #27ae60;
}}
a {{
    color: #667eea;
    text-decoration: none;
    font-weight: 500;
}}
a:hover {{
    color: #764ba2;
    text-decoration: underline;
}}
.toggle-icon {{
    display: inline-block;
    width: 20px;
    transition: transform 0.3s;
    font-size: 12px;
}}
.toggle-icon.open {{
    transform: rotate(90deg);
}}
.footer {{
    margin-top: 40px;
    padding-top: 30px;
    border-top: 2px solid #e0e0e0;
    color: #7f8c8d;
    font-size: 14px;
    text-align: center;
}}
.legend {{
    display: flex;
    gap: 30px;
    justify-content: center;
    margin: 20px 0;
    padding: 15px;
    background: #f8f9fa;
    border-radius: 8px;
}}
.legend-item {{
    display: flex;
    align-items: center;
    gap: 8px;
}}
.legend-color {{
    width: 30px;
    height: 20px;
    border-radius: 4px;
}}
</style>
</head>
<body>
<div class="container">
<h1>MOSS Plagiarism Report <span class="offline-badge">✓ COMPLETE OFFLINE</span></h1>

<div class="info">
<strong>✅ Complete Offline Report - Works Forever!</strong><br>
• All comparison pages & frames saved locally - no internet required<br>
• Click on any student row to expand and see detailed plagiarism cases<br>
• Click blue links to see side-by-side code comparisons<br>
• Same-student comparisons excluded<br>
• Results sorted alphabetically by student name
</div>

<div class="stats">
<div class="stat-box">
<div class="stat-number">{len(student_data)}</div>
<div class="stat-label">Students Analyzed</div>
</div>
<div class="stat-box">
<div class="stat-number">{sum(len(d['students_matched']) for d in student_data.values()) // 2}</div>
<div class="stat-label">Unique Pairs</div>
</div>
<div class="stat-box">
<div class="stat-number">{len([s for s, d in student_data.items() if d['max_similarity'] >= 70])}</div>
<div class="stat-label">High Risk Cases</div>
</div>
</div>

<div class="legend">
<div class="legend-item">
<div class="legend-color" style="background:#e74c3c;"></div>
<span>🔴 High Risk (≥70%)</span>
</div>
<div class="legend-item">
<div class="legend-color" style="background:#f39c12;"></div>
<span>🟡 Medium Risk (40-69%)</span>
</div>
<div class="legend-item">
<div class="legend-color" style="background:#27ae60;"></div>
<span>🟢 Low Risk (<40%)</span>
</div>
</div>

<table>
<thead>
<tr>
<th style="width: 60px;">▶</th>
<th style="width: 25%;">Student Name</th>
<th style="width: 12%; text-align:center;">Students Matched</th>
<th style="width: 12%; text-align:center;">Total Cases</th>
<th style="width: 15%; text-align:center;">Max Similarity</th>
<th style="width: 15%; text-align:center;">Risk Level</th>
</tr>
</thead>
<tbody>
{table_html}
</tbody>
</table>

<div class="footer">
<p><strong>How to use this offline report:</strong></p>
<p>1. Review students with High Risk (red) or Medium Risk (yellow) flags</p>
<p>2. Click on a student row to see all their plagiarism cases</p>
<p>3. Click the blue file links to see detailed side-by-side code comparison</p>
<p>4. This report works completely offline and will never expire</p>
<br>
<p>Generated by MOSS (Measure of Software Similarity) - Stanford University</p>
<p>Complete offline version - All comparison pages and frames stored locally</p>
</div>
</div>

<script>
function toggleDetails(studentId) {{
    const details = document.querySelectorAll('.detail-' + studentId);
    const icon = document.getElementById('icon-' + studentId);
    const isHidden = details[0].style.display === 'none';
    
    details.forEach(row => {{
        row.style.display = isHidden ? 'table-row' : 'none';
    }});
    
    if (isHidden) {{
        icon.classList.add('open');
        icon.textContent = '▼';
    }} else {{
        icon.classList.remove('open');
        icon.textContent = '▶';
    }}
}}

document.addEventListener('keydown', function(e) {{
    if (e.key === 'e' || e.key === 'E') {{
        const firstDetail = document.querySelector('.detail-row');
        const shouldShow = firstDetail.style.display === 'none';
        
        document.querySelectorAll('.detail-row').forEach(row => {{
            row.style.display = shouldShow ? 'table-row' : 'none';
        }});
        
        document.querySelectorAll('.toggle-icon').forEach(icon => {{
            if (shouldShow) {{
                icon.classList.add('open');
                icon.textContent = '▼';
            }} else {{
                icon.classList.remove('open');
                icon.textContent = '▶';
            }}
        }});
    }}
}});
</script>
</body>
</html>'''
    
    return html

def process_complete_offline_report(input_file, output_dir):
    """Create a complete offline MOSS report with all frames"""
    if not os.path.exists(input_file):
        print(f"❌ Error: File not found: {input_file}")
        return False
    
    print(f"📖 Reading {input_file}...")
    with open(input_file, 'r', encoding='utf-8', errors='ignore') as f:
        html_content = f.read()
    
    print("🔍 Parsing comparisons...")
    rows = parse_moss_html(html_content)
    print(f"   Found {len(rows)} inter-student comparisons")
    
    if not rows:
        print("⚠️  No inter-student comparisons found")
        return False
    
    # Create output directory
    os.makedirs(output_dir, exist_ok=True)
    comparisons_dir = os.path.join(output_dir, "comparisons")
    os.makedirs(comparisons_dir, exist_ok=True)
    
    print(f"\n📥 Downloading comparison pages with all frames...")
    print(f"   Total to download: {len(rows)} pages (with frame files)")
    print(f"   This may take 5-10 minutes...\n")
    
    downloaded = 0
    failed = 0
    
    for i, row in enumerate(rows, 1):
        print(f"   [{i}/{len(rows)}] Downloading match #{i}...", end=' ')
        
        if download_comparison_with_frames(row['url1'], comparisons_dir, i):
            row['local_file1'] = f"comparisons/match{i:03d}.html"
            row['local_file2'] = f"comparisons/match{i:03d}.html"
            downloaded += 1
            print("✓")
        else:
            failed += 1
            row['local_file1'] = row['url1']  # Fallback to online URL
            row['local_file2'] = row['url2']
            print("✗")
        
        # Small delay to avoid overwhelming the server
        time.sleep(0.2)
    
    print(f"\n   ✅ Downloaded: {downloaded}")
    if failed > 0:
        print(f"   ⚠️  Failed: {failed} (will use online URLs as fallback)")
    
    print("\n👥 Creating student summary...")
    student_data = create_student_summary(rows)
    print(f"   Analyzed {len(student_data)} students")
    
    print("✨ Generating complete offline HTML report...")
    offline_html = create_offline_html(student_data, html_content)
    
    output_file = os.path.join(output_dir, "MOSS_REPORT.html")
    with open(output_file, 'w', encoding='utf-8') as f:
        f.write(offline_html)
    
    print(f"\n✅ Complete offline report created!")
    print(f"📁 Location: {os.path.abspath(output_dir)}")
    
    # Print stats
    high_risk = [s for s, d in student_data.items() if d['max_similarity'] >= 70]
    if high_risk:
        print(f"\n⚠️  High risk students ({len(high_risk)}):")
        for student in sorted(high_risk):
            print(f"   • {student} - Max similarity: {student_data[student]['max_similarity']}%")
    
    return True

def main():
    print("=" * 70)
    print("📦 MOSS Complete Offline Report Creator")
    print("   Downloads ALL frames and dependencies!")
    print("=" * 70)
    print()
    
    report_html = "plagiarism_reports/c/moss_report_c.html"
    output_dir = "MOSS_COMPLETE_OFFLINE"
    
    if not os.path.exists(report_html):
        print(f"❌ Error: {report_html} not found!")
        print("   Please run check_plagiarism.py first")
        return
    
    success = process_complete_offline_report(report_html, output_dir)
    
    if success:
        print("\n" + "=" * 70)
        print("✅ COMPLETE OFFLINE PACKAGE CREATED!")
        print("=" * 70)
        print(f"\n📦 Package location: {os.path.abspath(output_dir)}/")
        print("\n📋 Contents:")
        print(f"   • MOSS_REPORT.html           ← Main report (open this)")
        print(f"   • comparisons/               ← All comparison pages + frames")
        print("\n💡 How to share:")
        print("   1. Zip the MOSS_COMPLETE_OFFLINE folder")
        print("   2. Upload to Google Drive")
        print("   3. Professor downloads & unzips")
        print("   4. Opens MOSS_REPORT.html")
        print("   5. Click any link to see code comparisons")
        print("   6. Works forever - no internet needed!")
        
        # Zip it
        print("\n📦 Creating zip file...")
        import shutil
        shutil.make_archive(output_dir, 'zip', output_dir)
        print(f"✅ Created: {output_dir}.zip")

if __name__ == "__main__":
    main()


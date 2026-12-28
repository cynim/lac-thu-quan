// Vietnamese for the pages the reader serves. The pages stay in English in the
// source; the reader sends this file only while its own language is Vietnamese.
// Text is swapped in place, so names of books and folders are left alone.
(() => {
  const D = {
    // Khung chung
    "Home": "Trang chủ", "File Manager": "Quản lý tệp", "Plugins": "Tiện ích", "Settings": "Cài đặt", "Fonts": "Phông chữ",
    "Cancel": "Hủy", "Confirm": "Xác nhận", "Notice": "Thông báo", "Confirm action": "Xác nhận thao tác",
    "Close Dialog": "Đóng", "Dismiss": "Đóng", "Files": "Quản lý tệp",
    "Lạc Thư Quán • Open Source • Based on CrossInk": "Lạc Thư Quán • Mã nguồn mở • Dựa trên CrossInk",
    "Upload": "Tải lên", "Delete": "Xóa", "Download": "Tải xuống", "Loading...": "Đang tải...", "Error": "Lỗi",
    // Trang chủ
    "Device Status": "Trạng thái máy", "Serial #": "Số sê-ri", "Version": "Phiên bản", "WiFi Status": "Trạng thái Wi-Fi",
    "Connected": "Đã kết nối", "IP Address": "Địa chỉ IP", "Free Memory": "Bộ nhớ trống", "N/A": "Không có", "Not found": "Không có",
    // Quản lý tệp
    "📤 Upload": "📤 Tải lên", "📁 New Folder": "📁 Thư mục mới", "🗑️ Delete Selected": "🗑️ Xóa mục đã chọn",
    "⚠️ Some files failed to upload": "⚠️ Một số tệp tải lên bị lỗi", "Retry All Failed Uploads": "Tải lại các tệp lỗi", "Retry": "Thử lại",
    "Contents": "Nội dung", "Name": "Tên", "Type": "Loại", "Size": "Cỡ", "Actions": "Thao tác", "FOLDER": "MỤC",
    "This folder is empty": "Thư mục này trống", "An error occurred while loading the files": "Có lỗi khi tải danh sách tệp",
    "Delete File": "Xóa tệp", "Delete Folder": "Xóa thư mục", "Move File": "Chuyển tệp", "Rename File": "Đổi tên tệp",
    "📤 Upload File": "📤 Tải tệp lên", "Select a file to upload to": "Chọn tệp để tải lên",
    "⬇ Drop files here — or click to browse": "⬇ Thả tệp vào đây, hoặc bấm để chọn",
    "Optimize EPUB": "Tối ưu EPUB", "Advanced Mode": "Chế độ nâng cao", "Rename from Book Metadata": "Đổi tên theo thông tin sách",
    "Use Title - Author.epub when available": "Đặt dạng Tên truyện - Tác giả.epub nếu có thông tin",
    "⚫ True-Grayscale": "⚫ Ảnh xám chuẩn", "📏 Max 480×800px": "📏 Tối đa 480×800px", "🔧 Fix SVG": "🔧 Sửa SVG",
    "Split Long Sections": "Chia phần quá dài", "Break oversized chapters into smaller reader-friendly sections": "Chia chương quá lớn thành các phần nhỏ, máy đọc nhẹ hơn",
    "Keep Cover in Color": "Giữ bìa màu", "Resize the cover safely without grayscale conversion": "Thu nhỏ bìa, không chuyển sang ảnh xám",
    "Remove Embedded Fonts": "Bỏ phông trong sách", "Use the reader's selected font": "Dùng phông đang chọn trên máy",
    "📦 JPEG Quality": "📦 Chất lượng JPEG", "📖 Characters per Page": "📖 Số ký tự mỗi trang",
    "Character count used for stable page-number metadata": "Dùng để tính số trang cố định",
    "📱 Target Device": "📱 Máy đọc", "Auto": "Tự động", "↻ Rotation Direction": "↻ Chiều xoay", "CCW": "Ngược chiều", "CW": "Cùng chiều",
    "📐 Min Overlap": "📐 Phần chồng tối thiểu", "📥 Auto-Download Log": "📥 Tự tải nhật ký", "Export detailed log with statistics": "Lưu nhật ký chi tiết kèm số liệu",
    "Remember Settings": "Nhớ lựa chọn", "Store these upload options in this browser": "Lưu các tùy chọn này trong trình duyệt",
    "🖼️ Image Processing Options": "🖼️ Tùy chọn xử lý ảnh", "Cover": "Bìa", "Separator": "Ngăn cách", "Normal": "Thường",
    "H-Split": "Chia ngang", "V-Split": "Chia dọc", "Rotate": "Xoay",
    "⚠️ Converting will modify files and can break hash‑based sync. ⚠️": "⚠️ Tối ưu sẽ sửa tệp, đồng bộ theo mã nội dung tệp có thể mất khớp. ⚠️",
    "Please back up or disable sync before proceeding.": "Hãy sao lưu hoặc tắt đồng bộ trước khi làm.",
    "Optimize & Upload": "Tối ưu và tải lên", "📋 Conversion Log": "📋 Nhật ký chuyển đổi",
    "Create a new folder in": "Tạo thư mục mới trong", "Create Folder": "Tạo thư mục", "Folder name... (use . for hidden)": "Tên thư mục... (thêm . ở đầu để ẩn)",
    "🗑️ Delete Item(s)": "🗑️ Xóa mục",
    "⚠️ This action cannot be undone. Folders and everything inside them will be deleted.": "⚠️ Không thể hoàn tác. Thư mục và mọi thứ bên trong sẽ bị xóa.",
    "Are you sure you want to delete the following item(s)?": "Bạn có chắc muốn xóa các mục sau?", "Deleting...": "Đang xóa...",
    "✏️ Rename File": "✏️ Đổi tên tệp", "Renaming": "Đang đổi tên", "Rename": "Đổi tên", "New file name...": "Tên tệp mới...",
    "📂 Move File": "📂 Chuyển tệp", "Moving": "Đang chuyển", "Move": "Chuyển", "/Destination/Folder": "/Thư mục/Đích",
    "🖼️ Preview": "🖼️ Xem trước", "Previous Image": "Ảnh trước", "Next Image": "Ảnh sau",
    "Minimum Quality": "Chất lượng thấp nhất", "Low Quality": "Chất lượng thấp", "Medium-Low Quality": "Chất lượng khá thấp",
    "Medium Quality": "Chất lượng vừa", "High Quality": "Chất lượng cao", "Maximum Quality": "Chất lượng cao nhất",
    "Upload cancelled by User!": "Đã hủy tải lên.", "All uploads complete!": "Đã tải lên xong tất cả!",
    "Please select at least one file!": "Hãy chọn ít nhất một tệp.", "Please select at least one item to delete.": "Hãy chọn ít nhất một mục để xóa.",
    "Please enter a folder name!": "Hãy nhập tên thư mục.", "Please enter a new name.": "Hãy nhập tên mới.", "Please enter a destination folder.": "Hãy nhập thư mục đích.",
    "Failed to create folder - network error": "Không tạo được thư mục: lỗi mạng", "Failed to rename - network error": "Không đổi được tên: lỗi mạng",
    "Failed to move - network error": "Không chuyển được: lỗi mạng", "Failed to delete - network error": "Không xóa được: lỗi mạng",
    "JSZip library not available. Conversion will proceed without image picker.": "Thiếu thư viện JSZip. Vẫn tối ưu được, nhưng không chọn ảnh được.",
    "Folder name cannot contain \" * : < > ? / \\ | and must not be . or ..": "Tên thư mục không được chứa \" * : < > ? / \\ | và không được là . hoặc ..",
    "File name cannot contain \" * : < > ? / \\ | and must not be . or ..": "Tên tệp không được chứa \" * : < > ? / \\ | và không được là . hoặc ..",
    "✓ Success": "✓ Xong", "✗ Failed": "✗ Lỗi", "📊 Conversion Summary": "📊 Tổng kết chuyển đổi", "📊 Batch Conversion Summary": "📊 Tổng kết chuyển đổi hàng loạt",
    "Files processed": "Số tệp đã xử lý", "Images found": "Số ảnh tìm thấy", "Original size": "Kích thước gốc", "Optimized size": "Sau khi tối ưu", "Saved": "Đã giảm",
    "Total original": "Tổng kích thước gốc", "Total optimised": "Tổng sau tối ưu", "Total saved": "Tổng đã giảm", "Total time": "Tổng thời gian",
    "EPUB repairs": "Sửa lỗi EPUB", "None needed": "Không cần",
    // Phông chữ
    "Installed Fonts": "Phông đã cài", "Upload Font": "Tải phông lên", "Dismiss Font Notification": "Đóng thông báo phông",
    "No fonts installed": "Chưa cài phông nào", "Failed to load font list": "Không tải được danh sách phông",
    "No supported font files found in the selected folder.": "Thư mục đã chọn không có tệp phông dùng được.",
    "No supported font files selected.": "Chưa chọn tệp phông dùng được.", "Please select files from a single font family.": "Hãy chọn các tệp của cùng một họ phông.",
    "Upload .cpfont font packs. Scalable .ttf/.otf fonts require a supported PSRAM device.": "Tải lên gói phông .cpfont. Phông .ttf/.otf cần máy có PSRAM.",
    "Upload .cpfont packs or static .ttf/.otf/.ttc fonts (up to 2 MiB per file). Collections use the first face.": "Tải lên gói .cpfont hoặc phông tĩnh .ttf/.otf/.ttc (tối đa 2 MiB mỗi tệp). Tệp nhiều phông chỉ dùng phông đầu.",
    // Cài đặt
    "Save Settings": "Lưu cài đặt", "Saving...": "Đang lưu...", "Save failed": "Lưu thất bại", "Failed to load": "Không tải được",
    "Settings saved successfully!": "Đã lưu cài đặt!", "No changes to save.": "Không có thay đổi nào.", "Failed to load settings": "Không tải được cài đặt", "Try again": "Thử lại", "Not enough memory to save settings. Restart the reader and try again.": "Máy thiếu bộ nhớ nên chưa lưu cài đặt. Khởi động lại máy rồi thử lại.",
    "Failed to load status bars": "Không tải được thanh trạng thái", "Status bars saved.": "Đã lưu thanh trạng thái.", "Save Status Bars": "Lưu thanh trạng thái",
    "Book title": "Tên sách", "Chapter title": "Tên chương",
    "OPDS Servers": "Máy chủ OPDS", "+ Add Server": "+ Thêm máy chủ", "No OPDS servers configured": "Chưa có máy chủ OPDS",
    "Server Name": "Tên máy chủ", "Username": "Tên đăng nhập", "Password": "Mật khẩu", "Filename": "Tên tệp", "Save": "Lưu", "Save Default": "Lưu mặc định",
    "Download Folder": "Thư mục tải về", "Default Download Folder": "Thư mục tải về mặc định", "Folder Path": "Đường dẫn thư mục", "Use Server Filename": "Dùng tên tệp của máy chủ",
    "Used by servers set to Use Default. Blank means SD root.": "Dành cho máy chủ chọn Dùng mặc định. Để trống là thư mục gốc của thẻ.",
    "Use Default": "Dùng mặc định", "Custom Folder": "Thư mục riêng", "SD Root": "Thư mục gốc của thẻ", "SD Card Root": "Thư mục gốc của thẻ", "Title - Author": "Tên truyện - Tác giả", "Author - Title": "Tác giả - Tên truyện",
    "Enter folder path": "Nhập đường dẫn thư mục", "Enter a folder path, or choose Use Default.": "Hãy nhập đường dẫn, hoặc chọn Dùng mặc định.",
    "Default download folder saved!": "Đã lưu thư mục tải về mặc định!", "Folder saved, but settings could not be refreshed": "Đã lưu thư mục, nhưng chưa tải lại được cài đặt",
    "OPDS server saved!": "Đã lưu máy chủ OPDS!", "OPDS server deleted": "Đã xóa máy chủ OPDS", "Delete this OPDS server?": "Xóa máy chủ OPDS này?",
    "Wi-Fi Networks": "Mạng Wi-Fi", "+ Add Network": "+ Thêm mạng", "No Wi-Fi networks saved": "Chưa lưu mạng Wi-Fi nào", "Last connected network": "Mạng kết nối gần nhất",
    "SSID is required.": "Hãy nhập tên mạng (SSID).", "Wi-Fi network saved!": "Đã lưu mạng Wi-Fi!", "Wi-Fi network deleted": "Đã xóa mạng Wi-Fi", "Delete this Wi-Fi network?": "Xóa mạng Wi-Fi này?",
    "Change Document Matching? Books get new ids, so the next sync checks every book again. Progress already uploaded stays under the old ids until you merge books in the web app.":
      "Đổi cách khớp tài liệu? Sách sẽ có ID mới, nên lần đồng bộ tới sẽ kiểm tra lại mọi cuốn. Tiến độ đã tải lên vẫn nằm dưới ID cũ cho đến khi bạn gộp sách trong ứng dụng web.",
    // Tiện ích
    "No plugins available. Check the Plugin System setting on the reader.": "Chưa có tiện ích nào. Kiểm tra mục hệ thống tiện ích trong cài đặt của máy.",
    "Could not load plugins.": "Không tải được tiện ích.", "Failed to load plugin.": "Không tải được tiện ích.",
    // Máy trả về
    "Missing path": "Thiếu đường dẫn", "Invalid path": "Đường dẫn không hợp lệ", "Item not found": "Không tìm thấy mục này", "Failed to open file": "Không mở được tệp",
    "Access denied to protected path": "Không được phép vào thư mục hệ thống", "Failed to create file on SD card": "Không tạo được tệp trên thẻ SD",
    "Failed to write to SD card - disk may be full": "Không ghi được vào thẻ SD, có thể thẻ đã đầy", "Upload ended before all file data arrived": "Tải lên bị ngắt giữa chừng",
    "Failed to write final data to SD card": "Không ghi được phần cuối vào thẻ SD", "Failed to finish file on SD card": "Không hoàn tất được tệp trên thẻ SD",
    "Unknown error during upload": "Lỗi không rõ khi tải lên", "Upload aborted": "Đã dừng tải lên", "Missing folder name": "Thiếu tên thư mục", "Invalid folder name": "Tên thư mục không hợp lệ",
    "Parent directory does not exist": "Thư mục cha không tồn tại", "Folder already exists": "Thư mục đã có sẵn", "Failed to create folder": "Không tạo được thư mục",
    "Folder could not be added to the directory listing": "Không thêm được thư mục vào danh sách", "New name cannot be empty": "Tên mới không được để trống",
    "Cannot rename protected item": "Không đổi tên được mục hệ thống", "Cannot rename to protected path": "Không dùng được tên của hệ thống", "Only files can be renamed": "Chỉ đổi tên được tệp",
    "Target already exists": "Đã có tệp trùng tên", "Renaming a book cannot change its file type": "Đổi tên sách không được đổi đuôi tệp",
    "Target filename has saved reading data. Choose another filename.": "Tên này đã có dữ liệu đọc. Hãy chọn tên khác.",
    "Could not rename file while preserving saved reading data": "Không đổi được tên mà vẫn giữ dữ liệu đọc",
    "Invalid destination": "Đích không hợp lệ", "Cannot move protected item": "Không chuyển được mục hệ thống", "Cannot move into protected folder": "Không chuyển được vào thư mục hệ thống",
    "Only files can be moved": "Chỉ chuyển được tệp", "Destination not found": "Không tìm thấy thư mục đích", "Destination is not a folder": "Đích không phải thư mục", "Failed to move file": "Không chuyển được tệp",
    "Network error": "Lỗi mạng", "Network error - upload interrupted": "Lỗi mạng, tải lên bị ngắt", "Network connection lost": "Mất kết nối mạng", "Upload failed": "Tải lên thất bại",
    "Failed to save settings": "Không lưu được cài đặt", "Failed to save status bars": "Không lưu được thanh trạng thái", "Could not save OPDS server": "Không lưu được máy chủ OPDS",
    "Cannot add server (limit reached)": "Đã đủ số máy chủ tối đa", "Cannot add network (limit reached)": "Đã đủ số mạng tối đa",
    "Failed to update Wi-Fi network": "Không sửa được mạng Wi-Fi", "Failed to delete Wi-Fi network": "Không xóa được mạng Wi-Fi",
    "connection failed": "kết nối thất bại", "unknown error": "lỗi không rõ",
  };
  const stage = { "Converting & uploading": "Đang tối ưu và tải lên", "Uploading": "Đang tải lên" };
  // Messages with a number or a name inside. Each keeps the name as it is.
  const R = [
    [/^(\d+) folders?, (\d+) files?, (.+)$/, (m) => `${m[1]} thư mục, ${m[2]} tệp, ${m[3]}`],
    [/^(\d+) images?$/, (m) => `${m[1]} ảnh`],
    [/^(\d+) images? \(all selectable\)$/, (m) => `${m[1]} ảnh (chọn được tất cả)`],
    [/^(\d+) images \((\d+) selectable, (.+)\)$/, (m) => `${m[1]} ảnh (chọn được ${m[2]}, ${m[3].replace(/covers?/, "bìa").replace(/separators?/, "ngăn cách")})`],
    [/^📏 Max (.+)$/, (m) => `📏 Tối đa ${m[1]}`],
    [/^Auto \((.+)\)$/, (m) => `Tự động (${m[1]})`],
    [/^Batch mode: (\d+) EPUB\(s\) will use auto settings$/, (m) => `Nhiều tệp: ${m[1]} EPUB dùng cài đặt tự động`],
    [/^Reading metadata for (.+) (\(\d+\/\d+\))\.\.\.$/, (m) => `Đang đọc thông tin ${m[1]} ${m[2]}...`],
    [/^Converting (.+) (\(\d+\/\d+\))\.\.\.$/, (m) => `Đang tối ưu ${m[1]} ${m[2]}...`],
    [/^(Converting & uploading|Uploading) (.+)$/, (m) => `${stage[m[1]]} ${m[2]}`],
    [/^Conversion failed, uploading original (.+)\.\.\.$/, (m) => `Tối ưu lỗi, đang tải tệp gốc ${m[1]}...`],
    [/^Upload complete: (.+)$/, (m) => `Đã tải lên: ${m[1]}`],
    [/^(\d+\/\d+) uploaded\. Failed: (.+)$/s, (m) => `Đã tải lên ${m[1]}. Lỗi: ${m[2]}`],
    [/^(\d+) fixes applied$/, (m) => `Đã sửa ${m[1]} chỗ`],
    [/^Failed to delete (\d+) items?:\n(.*)$/s, (m) => `Không xóa được ${m[1]} mục:\n${m[2].split("\n").map(line).join("\n")}`],
    [/^Failed to preview images: (.*)\n\nConversion will proceed normally\.$/s, (m) => `Không xem trước được ảnh: ${m[1]}\n\nVẫn tối ưu bình thường.`],
    [/^Failed to check existing files: (.*)$/s, (m) => `Không kiểm tra được tệp có sẵn: ${m[1]}`],
    [/^Failed to load files: (.*)$/s, (m) => `Không tải được danh sách tệp: ${m[1]}`],
    [/^Failed to load settings: (.*)$/s, (m) => `Không tải được cài đặt: ${m[1]}`],
    [/^Failed to create folder: (.*)$/s, (m) => `Không tạo được thư mục: ${say(m[1])}`],
    [/^Failed to rename: (.*)$/s, (m) => `Không đổi được tên: ${say(m[1])}`],
    [/^Failed to move: (.*)$/s, (m) => `Không chuyển được: ${say(m[1])}`],
    [/^Error: (.*)$/s, (m) => `Lỗi: ${say(m[1])}`],
    [/^Delete font family "(.*)"\?$/, (m) => `Xóa họ phông "${m[1]}"?`],
    [/^Failed to delete "(.*)"$/, (m) => `Không xóa được "${m[1]}"`],
    [/^(\d+) files? → family "(.*)"$/, (m) => `${m[1]} tệp → họ phông "${m[2]}"`],
    [/^Upload error on (.*)$/s, (m) => `Lỗi tải lên ở ${m[1]}`],
    [/^Failed on (.*)$/s, (m) => `Lỗi ở ${m[1]}`],
    [/^Delete error: (.*)$/s, (m) => `Lỗi khi xóa: ${say(m[1])}`],
    [/^Downloads to: (.*)$/, (m) => `Tải về: ${m[1]}`],
    [/^Loading (.+)\.\.\.$/, (m) => `Đang tải ${m[1]}...`],
    [/^No browser settings for (.+)\.$/, (m) => `${m[1]} không có cài đặt trên trình duyệt.`],
  ];
  // One line of a list of failures: "/path: reason", or the closing count.
  function line(row) {
    const more = /^\.\.\.and (\d+) more$/.exec(row);
    if (more) return `...và ${more[1]} mục nữa`;
    const cut = row.lastIndexOf(": ");
    return cut < 0 ? row : row.slice(0, cut + 2) + say(row.slice(cut + 2));
  }
  const own = (key) => Object.prototype.hasOwnProperty.call(D, key);
  function say(text) {
    const key = text.trim().replace(/[ \t\r\n]+/g, " ");
    if (own(key)) return D[key];
    const raw = text.trim();
    for (const [pattern, build] of R) {
      const m = pattern.exec(raw);
      if (m) return build(m);
    }
    return text;
  }
  // Names the user gave: never touched, even when one happens to read "Settings".
  const NAMES = ".file-link,.folder-link,.wordmark,.breadcrumb,.breadcrumbs,.image-name,.failed-file-name,#deleteItemList,#imagePreviewName,#renameItemName,#moveItemName,textarea,script,style";
  function text(node) {
    const from = node.nodeValue;
    if (!/[A-Za-z]{2}/.test(from) || !node.parentElement || node.parentElement.closest(NAMES)) return;
    const to = say(from);
    if (to !== from) node.nodeValue = from.match(/^\s*/)[0] + to + from.match(/\s*$/)[0];
  }
  const ATTRS = ["title", "placeholder", "aria-label"];
  function attrs(el) {
    for (const name of ATTRS) {
      const from = el.getAttribute(name);
      if (!from) continue;
      const to = say(from);
      if (to !== from) el.setAttribute(name, to);
    }
  }
  function walk(root) {
    if (root.nodeType === Node.TEXT_NODE) return text(root);
    if (root.nodeType !== Node.ELEMENT_NODE) return;
    attrs(root);
    const it = document.createTreeWalker(root, NodeFilter.SHOW_TEXT | NodeFilter.SHOW_ELEMENT);
    for (let n = it.nextNode(); n; n = it.nextNode()) n.nodeType === Node.TEXT_NODE ? text(n) : attrs(n);
  }
  document.documentElement.lang = "vi";
  // "<folder> - Files - Lạc Thư Quán": only the page name is ours to translate.
  const title = document.title.split(" - ");
  if (title.length > 1) title[title.length - 2] = say(title[title.length - 2]);
  document.title = title.join(" - ");
  walk(document.body);
  new MutationObserver((changes) => {
    for (const c of changes) {
      if (c.type === "characterData") text(c.target);
      else if (c.type === "attributes") attrs(c.target);
      else c.addedNodes.forEach(walk);
    }
  }).observe(document.body, { childList: true, subtree: true, characterData: true, attributes: true, attributeFilter: ATTRS });
})();

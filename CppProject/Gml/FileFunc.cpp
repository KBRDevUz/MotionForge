#include "Generated/Scripts.hpp"

#include "Asset/TextFile.hpp"
#include "AppHandler.hpp"
#include "../Prisma/PrismaArchive.hpp"
#include "../Blockbench/BlockbenchModel.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFileDialog>
#include <QInputDialog>

namespace CppProject
{
	QDirIterator* fileFindIt = nullptr;

	StringType motionforge_blockbench_convert(StringType filename, RealType targetFps)
	{
		if (App->headless)
			return "Blockbench import failed: interactive import is unavailable in headless mode; convert the file first and load the prepared .miobject";
		try
		{
			const auto animations = MotionForge::Blockbench::animationNames(filename.QStr());
			int clip = -1;
			if (!animations.isEmpty())
			{
				QStringList choices{"Bind pose (no animation)"};
				for (int i = 0; i < animations.size(); ++i)
					choices.append(QString::number(i + 1) + ": " + animations[i]);
				QInputDialog selection;
				selection.setWindowTitle("Import Blockbench animation");
				selection.setLabelText("Choose the animation to import as editable keyframes");
				selection.setComboBoxItems(choices);
				selection.setComboBoxEditable(false);
				selection.setTextValue(choices[1]);
				if (!App->ExecDialog(&selection)) return "";
				clip = choices.indexOf(selection.textValue()) - 1;
			}
			QFileDialog destination;
			destination.setWindowTitle("Save imported Blockbench assets");
			destination.setFileMode(QFileDialog::Directory);
			destination.setOption(QFileDialog::ShowDirsOnly, true);
			if (!App->ExecDialog(&destination) || destination.selectedFiles().isEmpty()) return "";
			return MotionForge::Blockbench::convertFile(filename.QStr(), destination.selectedFiles().first(), targetFps, clip);
		}
		catch (const std::exception& error)
		{
			return QString("Blockbench import failed: ") + QString::fromUtf8(error.what());
		}
	}

	StringType motionforge_prisma_inspect(StringType filename)
	{
		return MotionForge::Prisma::inspectFile(filename.QStr());
	}

	StringType motionforge_prisma_convert(StringType filename, RealType targetFps)
	{
		// Keep Prisma imports with the application instead of asking users to
		// find a generated scene in a second file picker.
		const QString destination = QDir(QCoreApplication::applicationDirPath()).filePath("Projects/prisma3d");
		if (!QDir().mkpath(destination))
			return "Prisma3D import failed: cannot create Projects/prisma3d next to MotionForge. Check folder permissions.";
		return MotionForge::Prisma::convertFile(filename.QStr(), destination, targetFps);
	}

	StringType motionforge_prisma_extract(StringType filename)
	{
		const QString parent = QFileDialog::getExistingDirectory(nullptr, "Extract Prisma3D files");
		if (parent.isEmpty()) return "";
		return MotionForge::Prisma::extractFile(filename.QStr(), parent);
	}

	BoolType file_delete(StringType file)
	{
		return lib_file_delete(file);
	}

	BoolType file_exists(StringType file)
	{
		return lib_file_exists(file);
	}

	void file_find_close()
	{
		deleteAndReset(fileFindIt);
	}

	StringType file_find_first(StringType dir, IntType attr)
	{
		deleteAndReset(fileFindIt);

		int wildCardIndex = dir.IndexOf("*"); // Wildcard not supported (unused in code)
		if (wildCardIndex >= 0)
			dir = dir.Left(wildCardIndex);

		QDir::Filters filters = QDir::NoDotAndDotDot;
		filters |= (attr & 16) ? QDir::Dirs : QDir::Files;

		fileFindIt = new QDirIterator(dir, filters);
		if (fileFindIt->hasNext())
			return filename_name(fileFindIt->next());

		return "";
	}

	StringType file_find_next()
	{
		if (fileFindIt && fileFindIt->hasNext())
			return filename_name(fileFindIt->next());
		
		return "";
	}

	BoolType file_rename(StringType src, StringType dst)
	{
		return lib_file_rename(src, dst);
	}

	void file_text_close(IntType id)
	{
		if (TextFile* tFile = FindTextFile(id))
			delete tFile;
	}

	BoolType file_text_eof(IntType id)
	{
		if (TextFile* tFile = FindTextFile(id))
			return tFile->IsEof();
		
		return false;
	}

	IntType file_text_open_append(StringType file)
	{
		QFile* qFile = new QFile(file);
		if (qFile->open(QFile::Append | QFile::Text))
			return (new TextFile(qFile, false))->id;
		else
			delete qFile;
		
		return -1;
	}

	IntType file_text_open_read(StringType file)
	{
		QFile* qFile = new QFile(file);
		if (qFile->open(QFile::ReadOnly | QFile::Text))
			return (new TextFile(qFile, true))->id;
		else
			delete qFile;
		
		return -1;
	}

	IntType file_text_open_write(StringType file)
	{
		QFile* qFile = new QFile(file);
		AddPerms(*qFile);
		
		if (qFile->open(QFile::WriteOnly | QFile::Text))
			return (new TextFile(qFile, false))->id;
		else
		{
			WARNING("Could not open file " + file.QStr() + ": " + qFile->errorString());
			delete qFile;
		}
		
		return -1;
	}

	StringType file_text_read_string(IntType id)
	{
		if (TextFile* tFile = FindTextFile(id))
			return tFile->ReadWord();
		
		return "";
	}

	StringType file_text_readln(IntType id)
	{
		if (TextFile* tFile = FindTextFile(id))
			return tFile->ReadLine();
		
		return "";
	}

	IntType file_text_write_string(IntType id, StringType str)
	{
		if (TextFile* tFile = FindTextFile(id))
			if (tFile->stream)
				*tFile->stream << str;
		
		return 0;
	}

	IntType file_text_writeln(IntType id)
	{
		if (TextFile* tFile = FindTextFile(id))
			if (tFile->stream)
				*tFile->stream << "\n";
		
		return 0;
	}

	StringType filename_change_ext(StringType file, StringType newext)
	{
		QFileInfo info(file);
		return info.path() + "/" + info.completeBaseName() + newext;
	}

	StringType filename_dir(StringType file)
	{
		return QFileInfo(file).path();
	}

	StringType filename_ext(StringType file)
	{
		QString suffix = QFileInfo(file).suffix();
		if (suffix.isEmpty())
			return "";
		
		return "." + suffix;
	}

	StringType filename_name(StringType file)
	{
		return QFileInfo(file).fileName();
	}

	StringType filename_path(StringType file)
	{
		return QFileInfo(file).path() + "/";
	}

	QStringList GetFilenameFilterList(StringType str)
	{
		if (str.IsEmpty())
			return QStringList();

		QStringList list;
		QStringList strSplit = str.Split('|');
		for (IntType i = 0; i < strSplit.size(); i += 2)
		{
			QString name = strSplit.at(i);
			QString filter = strSplit.at(i + 1);
			filter.replace(";", " ");

			IntType parIndex = name.indexOf("(");
			if (parIndex >= 0)
				name = name.left(parIndex - 1);

			list.append(name + " (" + filter + ")");
		}
		
		return list;
	}

	QString GetFilenameFilterDefaultSuffix(StringType str)
	{
		if (str.IsEmpty())
			return "";

		QStringList strSplit = str.Split('|');
		if (strSplit.size() < 2)
			return "";

		QString filter = strSplit.at(1);
		filter.replace(";", " ");
		
		QStringList patterns = filter.split(QChar(' '), Qt::SkipEmptyParts);
		for (const QString& pattern : patterns)
		{
			if (pattern.startsWith("*.") && pattern.size() > 2)
				return pattern.mid(2);
		}
		
		return "";
	}

	StringType get_open_filename_ext(StringType filter, StringType file, StringType dir, StringType caption)
	{
		QFileDialog fd;
		fd.setModal(true);
		fd.setAcceptMode(QFileDialog::AcceptOpen);
		fd.setFileMode(QFileDialog::ExistingFile);
		fd.setNameFilters(GetFilenameFilterList(filter));

		if (file != "")
		{
			if (!file.Contains("/") && !dir.IsEmpty())
				file = dir + "/" + file;
			fd.selectFile(file);
		}
		else if (!dir.IsEmpty())
			fd.setDirectory(dir);
		
		fd.setWindowTitle(caption);
		
		if (!App->ExecDialog(&fd))
			return "";

		QStringList files = fd.selectedFiles();
		if (files.size() > 0)
			return files[0];
		
		return "";
	}

	StringType get_save_filename_ext(StringType filter, StringType file, StringType dir, StringType caption)
	{
		QFileDialog fd;
		fd.setModal(true);
		fd.setAcceptMode(QFileDialog::AcceptSave);
		fd.setFileMode(QFileDialog::AnyFile);
		fd.setNameFilters(GetFilenameFilterList(filter));
		
		QString defaultSuffix = GetFilenameFilterDefaultSuffix(filter);
		if (!defaultSuffix.isEmpty())
			fd.setDefaultSuffix(defaultSuffix);
		
		if (file != "")
		{
			if (!file.Contains("/") && !dir.IsEmpty())
				file = dir + "/" + file;
			fd.selectFile(file);
		}
		else if (!dir.IsEmpty())
			fd.setDirectory(dir);
		
		fd.setWindowTitle(caption);
		if (!App->ExecDialog(&fd))
			return "";

		QStringList files = fd.selectedFiles();
		if (files.size() > 0)
		{
			QString filename = files[0];
			if (!defaultSuffix.isEmpty() && QFileInfo(filename).suffix().isEmpty())
				filename += "." + defaultSuffix;
			
			return filename;
		}
		
		return "";
	}

	IntType json_decode(StringType json)
	{
		return json_load_from_string(json);
	}
}

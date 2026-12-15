#pragma once

#include <QDialog>
#include <QString>

namespace CppProject
{
	class ErrorDialog : public QDialog
	{
	public:
		explicit ErrorDialog(const QString& error, const QString& logFile, QWidget* parent = nullptr);
		bool RestartRequested() const { return restartRequested; }

		static void ShowRestartFailure(const QString& failure, const QString& originalError);

	private:
		bool restartRequested = false;
	};
}

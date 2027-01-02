/*
    This file is part of Cute Chess.

    Cute Chess is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    Cute Chess is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with Cute Chess.  If not, see <http://www.gnu.org/licenses/>.
*/

#include <csignal>
#include <cstdlib>

#include <QtGlobal>
#include <QDebug>
#include <QLoggingCategory>
#include <QTextStream>
#include <QStringList>
#include <QFile>
#include <QFileInfo>
#include <QMetaType>
#include <QSysInfo>

#include <mersenne.h>
#include <enginemanager.h>
#include <enginebuilder.h>
#include <gamemanager.h>
#include <tournament.h>
#include <tournamentfactory.h>
#include <board/boardfactory.h>
#include <enginefactory.h>
#include <engineinstaller.h>
#include <extension.h>
#include <enginetextoption.h>
#include <openingsuite.h>
#include <sprt.h>
#include <board/syzygytablebase.h>
#include <board/result.h>

#include "cutechesscoreapp.h"
#include "matchparser.h"
#include "enginematch.h"

namespace {

EngineMatch* s_match = nullptr;

void sigintHandler(int param)
{
	Q_UNUSED(param);
	if (s_match != nullptr)
		s_match->stop();
	else
		abort();
}


struct EngineData
{
	EngineConfiguration config;
	TimeControl tc;
	QString book;
	int bookDepth;
};

bool readEngineConfig(const QString& name, EngineConfiguration& config)
{
	const auto app = CuteChessCoreApplication::instance();
	const auto engines = app->engineManager()->engines();
	for (const auto& engine : engines)
	{
		if (engine.name() == name)
		{
			config = engine;
			return true;
		}
	}
	return false;
}

bool parseEngine(const QStringList& args, EngineData& data)
{
	for (const auto& arg : args)
	{
		QString name = arg.section('=', 0, 0);
		QString val = arg.section('=', 1);
		if (name.isEmpty())
			continue;

		if (name == "conf")
		{
			if (!readEngineConfig(val, data.config))
			{
				qWarning() << "Unknown engine configuration:" << val;
				return false;
			}
		}
		else if (name == "name")
			data.config.setName(val);
		else if (name == "cmd")
			data.config.setCommand(val);
		else if (name == "dir")
			data.config.setWorkingDirectory(val);
		else if (name == "arg")
			data.config.addArgument(val);
		else if (name == "proto")
		{
			if (EngineFactory::protocols().contains(val))
				data.config.setProtocol(val);
			else
			{
				qWarning()<< "Usupported chess protocol:" << val;
				return false;
			}
		}
		// Line that are sent to the engine at startup, ie. before
		// starting the chess protocol.
		else if (name == "initstr")
			data.config.addInitString(val.replace("\\n", "\n"));
		// Should the engine be restarted after each game?
		else if (name == "restart")
		{
			EngineConfiguration::RestartMode mode;
			if (val == "auto")
				mode = EngineConfiguration::RestartAuto;
			else if (val == "on")
				mode = EngineConfiguration::RestartOn;
			else if (val == "off")
				mode = EngineConfiguration::RestartOff;
			else
			{
				qWarning() << "Invalid restart mode:" << val;
				return false;
			}

			data.config.setRestartMode(mode);
		}
		// Trust all result claims coming from the engine?
		else if (name == "trust")
		{
			data.config.setClaimsValidated(false);
		}
		// Scaling timeouts
		else if (name == "tscale")
		{
			bool ok = false;
			double value = val.toDouble(&ok);
			if (!ok || value < EngineConfiguration::timeoutScaleMin
				|| value > EngineConfiguration::timeoutScaleMax)
			{
				qWarning() << "Invalid timeout scale factor:" << val;
				return false;
			}
			data.config.setTimeoutScale(value);
		}
		// Time control (moves/time+increment)
		else if (name == "tc")
		{
			TimeControl tc(val);
			if (!tc.isValid())
			{
				qWarning() << "Invalid time control:" << val;
				return false;
			}

			data.tc.setInfinity(tc.isInfinite());
			data.tc.setHourglass(tc.isHourglass());
			data.tc.setTimePerTc(tc.timePerTc());
			data.tc.setMovesPerTc(tc.movesPerTc());
			data.tc.setTimeIncrement(tc.timeIncrement());
		}
		// Search time per move
		else if (name == "st")
		{
			bool ok = false;
			int moveTime = val.toDouble(&ok) * 1000.0;
			if (!ok || moveTime <= 0)
			{
				qWarning() << "Invalid search time:" << val;
				return false;
			}
			data.tc.setTimePerMove(moveTime);
		}
		// Time expiry margin
		else if (name == "timemargin")
		{
			bool ok = false;
			int margin = val.toInt(&ok);
			if (!ok || margin < 0)
			{
				qWarning() << "Invalid time margin:" << val;
				return false;
			}
			data.tc.setExpiryMargin(margin);
		}
		else if (name == "book")
			data.book = val;
		else if (name == "bookdepth")
		{
			if (val.toInt() <= 0)
			{
				qWarning() << "Invalid book depth limit:" << val;
				return false;
			}
			data.bookDepth = val.toInt();
		}
		else if (name == "whitepov")
		{
			data.config.setWhiteEvalPov(true);
		}
		else if (name == "depth")
		{
			if (val.toInt() <= 0)
			{
				qWarning() << "Invalid depth limit:" << val;
				return false;
			}
			data.tc.setPlyLimit(val.toInt());
		}
		else if (name == "nodes")
		{
			if (val.toLongLong() <= 0)
			{
				qWarning() << "Invalid node limit:" << val;
				return false;
			}
			data.tc.setNodeLimit(val.toLongLong());
		}
		else if (name == "ponder")
		{
			data.config.setPondering(true);
		}
		else if (name == "debug")
		{
			data.config.setDebugEnabled(true);
		}
		// Custom engine option
		else if (name.startsWith("option."))
			data.config.setOption(name.section('.', 1), val);
		else if (name == "stderr")
			data.config.setStderrFile(val);
		else
		{
			qWarning() << "Invalid engine option:" << name;
			return false;
		}
	}

	return true;
}

EngineMatch* parseMatch(const QStringList& args, QObject* parent)
{
	MatchParser parser(args);
	parser.addOption("-srand", QMetaType::UInt, 1, 1);
	parser.addOption("-tournament", QMetaType::QString, 1, 1);
	parser.addOption("-engine", QMetaType::QStringList, 1, -1, true);
	parser.addOption("-each", QMetaType::QStringList, 1);
	parser.addOption("-variant", QMetaType::QString, 1, 1);
	parser.addOption("-concurrency", QMetaType::Int, 1, 1);
	parser.addOption("-draw", QMetaType::QStringList);
	parser.addOption("-resign", QMetaType::QStringList);
	parser.addOption("-maxmoves", QMetaType::Int, 1, 1);
	parser.addOption("-tb", QMetaType::QString, 1, 1);
	parser.addOption("-tbpieces", QMetaType::Int, 1, 1);
	parser.addOption("-tbignore50", QMetaType::Bool, 0, 0);
	parser.addOption("-event", QMetaType::QString, 1, 1);
	parser.addOption("-games", QMetaType::QString, 1, 1);
	parser.addOption("-rounds", QMetaType::Int, 1, 1);
	parser.addOption("-sprt", QMetaType::QStringList);
	parser.addOption("-ratinginterval", QMetaType::Int, 1, 1);
	parser.addOption("-outcomeinterval", QMetaType::Int, 1, 1);
	parser.addOption("-resultformat", QMetaType::QString, 1, 1);
	parser.addOption("-debug", QMetaType::QString, 0, 1);
	parser.addOption("-openings", QMetaType::QStringList);
	parser.addOption("-bookmode", QMetaType::QString);
	parser.addOption("-pgnout", QMetaType::QStringList, 1, 3);
	parser.addOption("-epdout", QMetaType::QString, 1, 1);
	parser.addOption("-repeat", QMetaType::Int, 0, 1);
	parser.addOption("-noswap", QMetaType::Bool, 0, 0);
	parser.addOption("-reverse", QMetaType::Bool, 0, 0);
	parser.addOption("-recover", QMetaType::Bool, 0, 0);
	parser.addOption("-site", QMetaType::QString, 1, 1);
	parser.addOption("-wait", QMetaType::Int, 1, 1);
	parser.addOption("-seeds", QMetaType::UInt, 1, 1);
	if (!parser.parse())
		return nullptr;

	GameManager* manager = CuteChessCoreApplication::instance()->gameManager();

	QString ttype = parser.takeOption("-tournament").toString();
	if (ttype.isEmpty())
		ttype = "round-robin";
	Tournament* tournament = TournamentFactory::create(ttype, manager, parent);
	if (tournament == nullptr)
	{
		qWarning("Invalid tournament type: %s", qUtf8Printable(ttype));
		return nullptr;
	}

	EngineMatch* match = new EngineMatch(tournament, parent);

	QList<EngineData> engines;
	QStringList eachOptions;
	GameAdjudicator adjudicator;
	const OpeningSuite* openings = nullptr; // with the default policy
	int repetitions = 1;
	bool playsAllOpenings = false;

	const auto options = parser.options();
	for (const auto& option : options)
	{
		bool ok = true;
		const QString& name = option.name;
		const QVariant& value = option.value;
		Q_ASSERT(!value.isNull());

		// Chess engine
		if (name == "-engine")
		{
			EngineData engine;
			engine.bookDepth = 1000;
			ok = parseEngine(value.toStringList(), engine);
			if (ok)
				engines.append(engine);
		}
		// The engine options that apply to each engine
		else if (name == "-each")
			eachOptions = value.toStringList();
		// Chess variant (default: standard chess)
		else if (name == "-variant")
		{
			const QString variant(Extension::variant(value.toString()));
			ok = Chess::BoardFactory::variants().contains(variant);
			if (ok)
				tournament->setVariant(variant);
		}
		else if (name == "-concurrency")
		{
			ok = value.toInt() > 0;
			if (ok)
				manager->setConcurrency(value.toInt());
		}
		// Threshold for draw adjudication
		else if (name == "-draw")
		{
			QMap<QString, QString> params =
				option.toMap("movenumber|movecount|score");
			bool numOk = false;
			bool countOk = false;
			bool scoreOk = false;
			int moveNumber = params["movenumber"].toInt(&numOk);
			int moveCount = params["movecount"].toInt(&countOk);
			int score = params["score"].toInt(&scoreOk);

			ok = (numOk && countOk && scoreOk);
			if (ok)
				adjudicator.setDrawThreshold(moveNumber, moveCount, score);
		}
		// Threshold for resign adjudication
		else if (name == "-resign")
		{
			QMap<QString, QString> params = option.toMap("movecount|score|twosided=false");
			bool countOk = false;
			bool scoreOk = false;
			int moveCount = params["movecount"].toInt(&countOk);
			int score = params["score"].toInt(&scoreOk);
			bool twoSided = params["twosided"] == "true";

			ok = (countOk && scoreOk);
			if (ok)
				adjudicator.setResignThreshold(moveCount, -score, twoSided);
		}
		// Maximum game length before draw adjudication
		else if (name == "-maxmoves")
		{
			ok = value.toInt() >= 0;
			if (ok)
				adjudicator.setMaximumGameLength(value.toInt());
		}
		// Syzygy tablebase adjudication
		else if (name == "-tb")
		{
			adjudicator.setTablebaseAdjudication(true);
			QString path = value.toString();

			ok = SyzygyTablebase::initialize(path) &&
			     SyzygyTablebase::tbAvailable(3);
			if (!ok)
				qWarning("Could not load Syzygy tablebases");
		}
		// Syzygy tablebase pieces
		else if (name == "-tbpieces")
		{
			ok = value.toInt() > 2;
			if (ok)
				SyzygyTablebase::setPieces(value.toInt());
		}
		// Syzygy ignore 50-move-rule
		else if (name == "-tbignore50")
			SyzygyTablebase::setNoRule50();
		// Event name
		else if (name == "-event")
			tournament->setName(value.toString());
		// Number of games per encounter
		else if (name == "-games")
		{
			playsAllOpenings = value.toString() == "all";
			ok = playsAllOpenings || value.toInt() > 0;
			if (ok && !playsAllOpenings)
				tournament->setGamesPerEncounter(value.toInt());
		}
		// Multiplier for the number of tournament rounds
		else if (name == "-rounds")
		{
			if (!tournament->canSetRoundMultiplier())
			{
				qWarning("Tournament \"%s\" does not support "
					 "user-defined round multipliers",
					 qUtf8Printable(tournament->type()));
				ok = false;
			}
			else
			{
				int rounds = value.toInt(&ok);
				if (rounds <= 0)
					ok = false;
				else
					tournament->setRoundMultiplier(rounds);
			}
		}
		// SPRT-based stopping rule
		else if (name == "-sprt")
		{
			QMap<QString, QString> params = option.toMap("elo0|elo1|alpha|beta|twosided=false|model=bayesian|pairs=false");
			bool sprtOk[4];
			double elo0 = params["elo0"].toDouble(sprtOk);
			double elo1 = params["elo1"].toDouble(sprtOk + 1);
			double alpha = params["alpha"].toDouble(sprtOk + 2);
			double beta = params["beta"].toDouble(sprtOk + 3);

			bool twoSided = params["twosided"] == "true";
			bool normalized = params["model"] == "normalized";
			bool pairs = params["pairs"] == "true";

			ok = (sprtOk[0] && sprtOk[1] && sprtOk[2] && sprtOk[3]);
			if (ok && !twoSided && params["twosided"] != "false")
			{
				qWarning("Invalid value for the twosided parameter of -sprt: \"%s\"",
					 qUtf8Printable(params["twosided"]));
				ok = false;
			}
			if (ok && !normalized && params["model"] != "bayesian")
			{
				qWarning("Invalid value for the model parameter of -sprt: \"%s\"",
					 qUtf8Printable(params["model"]));
				ok = false;
			}
			if (ok && !pairs && params["pairs"] != "false")
			{
				qWarning("Invalid value for the pairs parameter of -sprt: \"%s\"",
					 qUtf8Printable(params["pairs"]));
				ok = false;
			}
			if (ok && pairs && !normalized)
			{
				qWarning("An SPRT over pairs needs model=normalized");
				ok = false;
			}
			if (ok && twoSided && (elo0 < 0.0 || elo0 >= elo1))
			{
				qWarning("A two-sided SPRT needs 0 <= elo0 < elo1");
				ok = false;
			}
			if (ok)
			{
				tournament->sprt()->initialize(elo0, elo1, alpha, beta, twoSided,
							       normalized ? Sprt::NormalizedModel
									  : Sprt::BayesianModel,
							       pairs);
			}
		}
		// Interval for rating list updates
		else if (name == "-ratinginterval")
			match->setRatingInterval(value.toInt());
		// Interval for outcome updates
		else if (name == "-outcomeinterval")
			match->setOutcomeInterval(value.toInt());
		// Format of the result list
		else if (name == "-resultformat")
		{
			if (value == "help")
			{
				qInfo() << "\nOption -resultformat accepts a comma separated list of fields or one of following format names:\n";
				const auto& map = tournament->namedResultFormats();
				for (auto it = map.constBegin(); it != map.constEnd(); ++it)
					qInfo() << qUtf8Printable(it.key()) << "\n  "
						<< qUtf8Printable(it.value());
				qInfo() <<"\nField tokens:";
				QString s;
				for (const QString& token: tournament->resultFieldTokens())
				{
					 s.append(qUtf8Printable(token));
					 s.append(" ");
				}
				qInfo() << "  " << qUtf8Printable(s);
				qInfo() <<"\nNamed shortcuts:";
				const auto& map2(tournament->resultFieldGroups());
				for (auto it = map2.constBegin(); it != map2.constEnd(); ++it)
					qInfo() << qUtf8Printable(it.key()) << "\n  "
						<< qUtf8Printable(it.value());

				delete match;
				delete tournament;
				return nullptr;
			}
			tournament->setResultFormat(value.toString().left(256).trimmed());
		}
		// Debugging mode. Prints all engine input and output.
		else if (name == "-debug")
		{
			QLoggingCategory::defaultCategory()->setEnabled(QtDebugMsg, true);
			match->setDebugMode(true);
			if (value == "all")
				eachOptions.append("debug");
			else if (value.typeId() != QMetaType::Bool)
				ok = false;
		}
		// Use an opening suite
		else if (name == "-openings")
		{
			QMap<QString, QString> params =
				option.toMap("file|format=pgn|order=sequential|plies=1024|start=1|policy=default");
			ok = !params.isEmpty();

			OpeningSuite::Format format = OpeningSuite::EpdFormat;
			if (params["format"] == "epd")
				format = OpeningSuite::EpdFormat;
			else if (params["format"] == "pgn")
				format = OpeningSuite::PgnFormat;
			else if (ok)
			{
				qWarning("Invalid opening suite format: \"%s\"",
					 qUtf8Printable(params["format"]));
				ok = false;
			}

			OpeningSuite::Order order = OpeningSuite::SequentialOrder;
			if (params["order"] == "sequential")
				order = OpeningSuite::SequentialOrder;
			else if (params["order"] == "random")
				order = OpeningSuite::RandomOrder;
			else if (ok)
			{
				qWarning("Invalid opening selection order: \"%s\"",
					 qUtf8Printable(params["order"]));
				ok = false;
			}

			using OpeningPolicy = Tournament::OpeningPolicy;
			OpeningPolicy policy = OpeningPolicy::DefaultPolicy;
			if (params["policy"] == "default")
				policy = OpeningPolicy::DefaultPolicy;
			else if (params["policy"] == "encounter")
				policy = OpeningPolicy::EncounterPolicy;
			else if (params["policy"] == "round")
				policy = OpeningPolicy::RoundPolicy;
			else if (ok)
			{
				qWarning("Invalid opening shift policy: \"%s\"",
					 qUtf8Printable(params["policy"]));
				ok = false;
			}

			int plies = params["plies"].toInt();
			int start = params["start"].toInt();

			ok = ok && plies > 0 && start > 0;
			if (ok)
			{
				tournament->setOpeningDepth(plies);
				tournament->setOpeningPolicy(policy);

				OpeningSuite* suite = new OpeningSuite(params["file"],
								       format,
								       order,
								       start - 1);
				if (order == OpeningSuite::RandomOrder)
					qInfo("Indexing opening suite...");
				ok = suite->initialize();
				if (ok)
				{
					tournament->setOpeningSuite(suite);
					if (policy == OpeningPolicy::DefaultPolicy)
						openings = suite;
				}
				else
					delete suite;
			}
		}
		else if (name == "-bookmode")
		{
			QString val = value.toString();
			if (val == "ram")
				match->setBookMode(OpeningBook::Ram);
			else if (val == "disk")
				match->setBookMode(OpeningBook::Disk);
			else
				ok = false;
		}
		// PGN file where the games should be saved
		else if (name == "-pgnout")
		{
			PgnGame::PgnMode mode = PgnGame::Verbose;
			QStringList list = value.toStringList();
			if (list.size() == 2 || list.size() == 3)
			{
				for (int i = 1; i < list.size(); i++)
				{
					if (list.at(i) == "min")
						mode = PgnGame::Minimal;
					else if (list.at(i) == "fi")
						tournament->setPgnWriteUnfinishedGames(false);
					else
						ok = false;
				}
			}
			if (ok)
				tournament->setPgnOutput(list.at(0), mode);
		}
		// FEN/EPD output file to save positions
		else if (name == "-epdout")
		{
			QString fileName = value.toString();
			tournament->setEpdOutput(fileName);
		}
		// Play every opening twice (default), or multiple times
		else if (name == "-repeat")
		{
			int rep = value.toInt(&ok);

			if (option.value.typeId() == QMetaType::Bool)
				rep = 2; // default
			if (ok && rep >= 1)
			{
				tournament->setOpeningRepetitions(rep);
				repetitions = rep;
			}
			else
				ok = false;
		}
		// Do not swap sides between paired engines
		else if (name == "-noswap")
			tournament->setSwapSides(false);
		// Use tournament schedule but with reverse sides
		else if (name == "-reverse")
			tournament->setReverseSides(true);
		// Recover crashed/stalled engines
		else if (name == "-recover")
			tournament->setRecoveryMode(true);
		// Site/location name
		else if (name == "-site")
			tournament->setSite(value.toString());
		// Set the random seed manually
		else if (name == "-srand")
		{
			uint seed = value.toUInt(&ok);
			if (ok)
				Mersenne::initialize(seed);
		}
		// Delay between games
		else if (name == "-wait")
		{
			ok = value.toInt() >= 0;
			if (ok)
				tournament->setStartDelay(value.toInt());
		}
		// How many players should be seeded?
		else if (name == "-seeds")
		{
			uint seedCount = value.toUInt(&ok);
			if (ok)
				tournament->setSeedCount(seedCount);
		}
		else
			qFatal("Unknown argument: \"%s\"", qUtf8Printable(name));

		if (!ok)
		{
			// Empty values default to boolean type
			if (value.isValid() && value.typeId() == QMetaType::Bool)
				qWarning("Empty value for option \"%s\"",
					 qUtf8Printable(name));
			else
			{
				QString val;
				if (value.typeId() == QMetaType::QStringList)
					val = value.toStringList().join(" ");
				else
					val = value.toString();
				qWarning("Invalid value for option \"%s\": \"%s\"",
					 qUtf8Printable(name), qUtf8Printable(val));
			}

			delete match;
			delete tournament;
			return nullptr;
		}
	}

	bool ok = true;

	if (!eachOptions.isEmpty())
	{
		QList<EngineData>::iterator it;
		for (it = engines.begin(); it != engines.end(); ++it)
		{
			ok = parseEngine(eachOptions, *it);
			if (!ok)
				break;
		}
	}

	const auto& constEngines = engines;
	for (const auto& engine : constEngines)
	{
		if (!engine.tc.isValid())
		{
			ok = false;
			qWarning("Invalid or missing time control");
			break;
		}

		if (engine.config.command().isEmpty())
		{
			ok = false;
			qCritical("missing chess engine command");
			break;
		}

		if (engine.config.protocol().isEmpty())
		{
			ok = false;
			qWarning("Missing chess protocol");
			break;
		}

		tournament->addPlayer(new EngineBuilder(engine.config),
				      engine.tc,
				      match->addOpeningBook(engine.book),
				      engine.bookDepth);
	}

	if (engines.size() < 2)
	{
		qWarning("At least two engines are needed");
		ok = false;
	}

	if (ok && playsAllOpenings)
	{
		const int count = openings != nullptr ? openings->size() : 0;
		if (count > 0)
			tournament->setGamesPerEncounter(count * repetitions);
		else
		{
			qWarning("-games all needs a file with -openings, and its default policy");
			ok = false;
		}
	}
	if (ok && tournament->gamesPerEncounter() % repetitions)
		qWarning("%d opening repetitions vs %d games per encounter",
			 repetitions, tournament->gamesPerEncounter());

	if (ok && tournament->sprt()->isOverPairs() && !tournament->hasGamePairs())
	{
		qWarning("An SPRT over pairs needs two engines, and each opening twice "
			 "with reversed colors, as with -games 2 -repeat");
		ok = false;
	}

	if (!ok)
	{
		delete match;
		delete tournament;
		return nullptr;
	}

	tournament->setAdjudicator(adjudicator);

	return match;
}

bool installEngine(EngineInstaller& installer, const QString& id, QTextStream& out)
{
	if (!installer.install(id))
	{
		qWarning("%s", qUtf8Printable(installer.errorString()));
		return false;
	}
	out << "Installed " << installer.engineName() << ", use it with -engine conf=\""
	    << installer.engineName() << "\"" << '\n';
	out.flush();
	return true;
}

// Each argument is the name of an engine, or that of a file with engines, which
// are all installed. Without arguments it says which engines there are.
int installEngines(const QStringList& arguments, QTextStream& out)
{
	const auto catalogs = Extension::catalogs();
	EngineInstaller known(CuteChessCoreApplication::engineFile());
	for (const auto& catalog : catalogs)
	{
		if (!known.loadCatalog(catalog.fileName, catalog.folder))
		{
			qWarning("%s", qUtf8Printable(known.errorString()));
			return 1;
		}
	}

	if (arguments.isEmpty())
	{
		if (known.entries().isEmpty())
		{
			qWarning("No extension has engines to install on this computer");
			return 1;
		}
		for (const auto& entry : known.entries())
		{
			out << entry.id.leftJustified(24) << entry.version.leftJustified(12)
			    << entry.variants.join(", ") << '\n'
			    << "    " << entry.website << '\n';
			if (!entry.needs.isEmpty())
				out << "    needs " << entry.needs << '\n';
		}
		return 0;
	}

	bool ok = true;
	for (const auto& argument : arguments)
	{
		const QFileInfo file(argument);
		if (!file.isFile())
		{
			ok = installEngine(known, argument, out) && ok;
			continue;
		}

		// The installer programs of an extension are in its own folder
		QString folder(file.absolutePath());
		for (const auto& catalog : catalogs)
		{
			if (QFileInfo(catalog.fileName) == file)
				folder = catalog.folder;
		}
		EngineInstaller installer(CuteChessCoreApplication::engineFile());
		if (!installer.loadCatalog(argument, folder))
		{
			qWarning("%s", qUtf8Printable(installer.errorString()));
			ok = false;
			continue;
		}
		if (installer.entries().isEmpty())
		{
			qWarning("%s has no engines for this computer", qUtf8Printable(argument));
			ok = false;
		}
		const auto entries = installer.entries();
		for (const auto& entry : entries)
			ok = installEngine(installer, entry.id, out) && ok;
	}
	return ok ? 0 : 1;
}

} // anonymous namespace

int main(int argc, char* argv[])
{
	// Register types for signal / slot connections
	qRegisterMetaType<Chess::Result>("Chess::Result");

	setvbuf(stdout, nullptr, _IONBF, 0);
	signal(SIGINT, sigintHandler);

	CuteChessCoreApplication app(argc, argv);

	QStringList arguments = CuteChessCoreApplication::arguments();
	arguments.takeFirst(); // application name

	// Use trivial command-line parsing for now
	QTextStream out(stdout);
	const auto& constArguments = arguments;
	for (const auto& arg : constArguments)
	{
		if (arg == "-v" || arg == "--version" || arg == "-version")
		{
			out << "cutechess-cli " << CUTECHESS_VERSION << '\n';
			out << "Using Qt version " << qVersion() << '\n';
			out << "Running on " << QSysInfo::prettyProductName();
			out << "/" << QSysInfo::currentCpuArchitecture() << '\n' << '\n';
			out << "Copyright (C) 2008-2023 Ilari Pihlajisto, Arto Jonsson ";
			out << "and contributors" << '\n';
			out << "This is free software; see the source for copying ";
			out << "conditions.  There is NO" << '\n' << "warranty; not even for ";
			out << "MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.";
			out << '\n' << '\n';

			return 0;
		}
		else if (arg == "--engines" || arg == "-engines")
		{
			const auto engines = app.engineManager()->engines();
			for (const auto& engine : engines)
				out << engine.name() << '\n';

			return 0;
		}
		else if (arg == "--help" || arg == "-help")
		{
			QFile file(":/help.txt");
			if (file.open(QIODevice::ReadOnly | QIODevice::Text))
				out << file.readAll();
			return 0;
		}
	}

	Extension::loadAll(CuteChessCoreApplication::applicationDirPath() + "/extensions");
	Extension::loadAll(app.configPath() + "/extensions");

	for (const char* option : {"-install", "--install"})
	{
		const auto index = arguments.indexOf(option);
		if (index >= 0)
			return installEngines(arguments.mid(index + 1), out);
	}

	s_match = parseMatch(arguments, &app);
	if (s_match == nullptr)
		return 1;
	QObject::connect(s_match, SIGNAL(finished()), &app, SLOT(quit()));

	s_match->start();
	return app.exec();
}

#include "qwtsurfaceplotterdata.h"

#include <cassert>

#include "fparser.hh"

ribi::QwtSurfacePlotterData::QwtSurfacePlotterData(
  const std::shared_ptr<FunctionParser>& function_parser,
  //const std::string& function_str,
  const double minx, const double maxx,
  const double miny, const double maxy,
  const double minz, const double maxz
  )
  : //m_function_parser(boost::make_shared<FunctionParser>())
    m_function_parser(function_parser)
{
  assert(m_function_parser);
  //m_function_parser->Parse(function_str,"x,y");
  //if (m_function_parser->GetParseErrorType() != FunctionParser::FP_NO_ERROR)
  //{
  //  std::stringstream s;
  //  s << "ribi::MyData::MyData: Cannot parse " << function_str;
  //  throw std::logic_error(s.str().c_str());
  //}

  setInterval(Qt::XAxis, QwtInterval(minx,maxx));
  setInterval(Qt::YAxis, QwtInterval(miny,maxy));
  setInterval(Qt::ZAxis, QwtInterval(minz,maxz));
}

double ribi::QwtSurfacePlotterData::value(const double x, const double y) const noexcept
{

  const double xs[2] = { x,y };
  const double z = m_function_parser->Eval(xs);
  //Points where the function cannot be evaluated (e.g. a division by zero) are plotted as zero
  return m_function_parser->EvalError() ? 0.0 : z;

  /*
  const double c = 0.842;

  const double v1 = x * x + ( y - c ) * ( y + c );
  const double v2 = x * ( y + c ) + x * ( y + c );

  return 1.0 / ( v1 * v1 + v2 * v2 );
  */
}
